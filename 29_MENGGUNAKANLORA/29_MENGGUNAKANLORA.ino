#include <Wire.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include "DFRobot_BloodOxygen_S.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

/* ================= I2C ================= */
#define I2C_SDA 8
#define I2C_SCL 9
#define I2C_ADDRESS 0x57

/* ================= GPS ================= */
#define GPS_RX 20
#define GPS_TX 21
#define GPS_BAUD 9600

/* ================= LORA E220 ================= */
#define LORA_RX 4
#define LORA_TX 3
#define LORA_M0 5
#define LORA_M1 6
#define LORA_AUX 10

SoftwareSerial loraSerial(LORA_RX, LORA_TX);

/* ================= BATCH CONFIG ================= */
#define BATCH_SIZE 10
#define RING_SIZE  8

/* ================= OBJECT ================= */
DFRobot_BloodOxygen_S_I2C max30102(&Wire, I2C_ADDRESS);
TinyGPSPlus gps;
SoftwareSerial gpsSerial(GPS_RX, GPS_TX);

/* ================= IMU STRUCT ================= */
typedef struct {
  uint32_t seq;
  float yaw;
  float pitch;
  float roll;
} imu_packet_t;

typedef struct {
  uint32_t seq_start;
  uint8_t  count;
  imu_packet_t sample[BATCH_SIZE];
} imu_batch_t;

/* ================= RING BUFFER ================= */
imu_batch_t ringBuf[RING_SIZE];
volatile uint8_t head = 0, tail = 0;

bool ringPush(const imu_batch_t &pkt) {
  uint8_t next = (head + 1) % RING_SIZE;
  if (next == tail) return false;
  ringBuf[head] = pkt;
  head = next;
  return true;
}

bool ringPop(imu_batch_t &pkt) {
  if (head == tail) return false;
  pkt = ringBuf[tail];
  tail = (tail + 1) % RING_SIZE;
  return true;
}

/* ================= ESP-NOW CALLBACK ================= */
void onEspNowRecv(const esp_now_recv_info_t *info,
                  const uint8_t *data,
                  int len)
{
  if (len != sizeof(imu_batch_t)) return;

  imu_batch_t batch;
  memcpy(&batch, data, sizeof(batch));

  if (batch.count == 0 || batch.count > BATCH_SIZE) return;

  ringPush(batch);
}

/* ================= SETUP ================= */
void setup()
{
  Serial.begin(115200);
  loraSerial.begin(9600);

  pinMode(LORA_M0, OUTPUT);
  pinMode(LORA_M1, OUTPUT);
  pinMode(LORA_AUX, INPUT);

  digitalWrite(LORA_M0, LOW);
  digitalWrite(LORA_M1, LOW); // NORMAL MODE

  Wire.begin(I2C_SDA, I2C_SCL);
  while (!max30102.begin()) {
    Serial.println("Waiting MAX30102...");
    delay(200);
  }
  max30102.sensorStartCollect();

  gpsSerial.begin(GPS_BAUD);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED");
    while (1);
  }

  esp_now_register_recv_cb(onEspNowRecv);
  Serial.println("SLAVE 2 READY + LORA");
}

/* ================= LOOP ================= */
void loop()
{
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  /* ===== IMU (HIGH RATE) ===== */
  imu_batch_t batch;
  if (ringPop(batch)) {
    for (uint8_t i = 0; i < batch.count; i++) {
      imu_packet_t &s = batch.sample[i];
      uint32_t seq = batch.seq_start + i;

      char imuBuf[80];
      sprintf(imuBuf, "[IMU] %lu YPR: %.2f %.2f %.2f\n",
              seq, s.yaw, s.pitch, s.roll);

      Serial.print(imuBuf);
      loraSerial.print(imuBuf);
    }
  }

  /* ===== GPS + OXIMETER ===== */
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 200) {
    lastPrint = millis();

    bool fix = gps.location.isValid();
    double lat = gps.location.lat();
    double lon = gps.location.lng();
    uint32_t sats = gps.satellites.value();

    max30102.getHeartbeatSPO2();
    int spo2 = max30102._sHeartbeatSPO2.SPO2;
    int hr   = max30102._sHeartbeatSPO2.Heartbeat;
    bool oxValid = (spo2 > 0 && hr > 0);

    Serial.println("\n[GPS]");
    loraSerial.println("\n[GPS]");

    Serial.print("  Fix        : ");
    Serial.println(fix ? "OK" : "NO FIX");
    loraSerial.print("  Fix        : ");
    loraSerial.println(fix ? "OK" : "NO FIX");

    Serial.print("  Satellites : ");
    Serial.println(sats);
    loraSerial.print("  Satellites : ");
    loraSerial.println(sats);

    Serial.print("  Latitude   : ");
    Serial.println(lat, 6);
    loraSerial.print("  Latitude   : ");
    loraSerial.println(lat, 6);

    Serial.print("  Longitude  : ");
    Serial.println(lon, 6);
    loraSerial.print("  Longitude  : ");
    loraSerial.println(lon, 6);

    Serial.println("\n[OXIMETER]");
    loraSerial.println("\n[OXIMETER]");

    if (oxValid) {
      Serial.print("  SpO2 %     : ");
      Serial.println(spo2);
      loraSerial.print("  SpO2 %     : ");
      loraSerial.println(spo2);

      Serial.print("  HR bpm     : ");
      Serial.println(hr);
      loraSerial.print("  HR bpm     : ");
      loraSerial.println(hr);
    } else {
      Serial.println("  NO INPUT");
      loraSerial.println("  NO INPUT");
    }
  }
}
