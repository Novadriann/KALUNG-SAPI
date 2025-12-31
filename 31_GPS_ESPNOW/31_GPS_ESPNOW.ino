#include <Wire.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

/* ================= GPS ================= */
#define GPS_RX 20
#define GPS_TX 21
#define GPS_BAUD 9600

/* ================= BATCH CONFIG ================= */
#define BATCH_SIZE 10
#define RING_SIZE  8

/* ================= OBJECT ================= */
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

  /* ===== GPS ===== */
  gpsSerial.begin(GPS_BAUD);

  /* ===== WIFI / ESP-NOW ===== */
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);

  Serial.print("SLAVE 2 MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED");
    while (1);
  }

  esp_now_register_recv_cb(onEspNowRecv);

  Serial.println("SLAVE 2 READY (IMU + GPS)");
}

/* ================= LOOP ================= */
void loop()
{
  /* ===== GPS DECODE ===== */
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  /* ===== PROCESS IMU BATCH (HIGH RATE ~100Hz) ===== */
  imu_batch_t batch;
  if (ringPop(batch)) {
    for (uint8_t i = 0; i < batch.count; i++) {
      imu_packet_t &s = batch.sample[i];
      uint32_t seq = batch.seq_start + i;

      Serial.printf("[IMU] %lu YPR: %.2f %.2f %.2f\n",
                    seq, s.yaw, s.pitch, s.roll);
    }
  }

  /* ===== GPS OUTPUT (LOW RATE) ===== */
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 200) {
    lastPrint = millis();

    bool fix = gps.location.isValid();
    double lat = gps.location.lat();
    double lon = gps.location.lng();
    uint32_t sats = gps.satellites.value();

    Serial.println("\n[GPS]");
    Serial.print("  Fix        : ");
    Serial.println(fix ? "OK" : "NO FIX");
    Serial.print("  Satellites : ");
    Serial.println(sats);
    Serial.print("  Latitude   : ");
    Serial.println(lat, 6);
    Serial.print("  Longitude  : ");
    Serial.println(lon, 6);
  }
}
