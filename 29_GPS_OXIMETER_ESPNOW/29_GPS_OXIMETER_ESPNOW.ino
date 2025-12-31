#include <Wire.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include "DFRobot_BloodOxygen_S.h"
#include <WiFi.h>
#include <esp_now.h>

/* ================= I2C ================= */
#define I2C_SDA 8
#define I2C_SCL 9
#define I2C_ADDRESS 0x57

/* ================= GPS ================= */
#define GPS_RX 20
#define GPS_TX 21
#define GPS_BAUD 9600

/* ================= OBJECT ================= */
DFRobot_BloodOxygen_S_I2C max30102(&Wire, I2C_ADDRESS);
TinyGPSPlus gps;
SoftwareSerial gpsSerial(GPS_RX, GPS_TX);

/* ================= IMU STRUCT (SAMA DENGAN SLAVE 1) ================= */
typedef struct {
  uint32_t seq;
  float yaw;
  float pitch;
  float roll;
} imu_packet_t;

imu_packet_t imuData;
volatile bool imuReceived = false;

unsigned long lastPrint = 0;

/* ================= ESP-NOW RECEIVE CALLBACK ================= */
void onEspNowRecv(const esp_now_recv_info_t *info,
                  const uint8_t *incomingData,
                  int len)
{
  if (len == sizeof(imu_packet_t)) {
    memcpy(&imuData, incomingData, sizeof(imu_packet_t));
    imuReceived = true;
  }
}

/* ================= PRINT TEMPLATE ================= */
void printTemplate(unsigned long t, bool fix,
                   double lat, double lon,
                   uint32_t sats,
                   bool oxValid, int spo2, int hr,
                   imu_packet_t imu)
{
  Serial.println("\n========== DATA ==========");
  Serial.print("T(ms): "); Serial.println(t);

  Serial.println("\n[GPS]");
  Serial.print("  Fix        : "); Serial.println(fix ? "OK" : "NO FIX");
  Serial.print("  Satellites : "); Serial.println(sats);
  Serial.print("  Latitude   : "); Serial.println(lat, 6);
  Serial.print("  Longitude  : "); Serial.println(lon, 6);

  Serial.println("\n[OXIMETER]");
  if (oxValid) {
    Serial.print("  SpO2 %     : "); Serial.println(spo2);
    Serial.print("  HR bpm     : "); Serial.println(hr);
  } else {
    Serial.println("  NO INPUT");
  }

  Serial.println("\n[IMU - YAW PITCH ROLL]");
  Serial.print("  Seq   : "); Serial.println(imu.seq);
  Serial.print("  Yaw   : "); Serial.println(imu.yaw, 2);
  Serial.print("  Pitch : "); Serial.println(imu.pitch, 2);
  Serial.print("  Roll  : "); Serial.println(imu.roll, 2);

  Serial.println("==========================");
}

/* ================= SETUP ================= */
void setup()
{
  Serial.begin(115200);
  delay(1000);

  Wire.begin(I2C_SDA, I2C_SCL);
  while (!max30102.begin()) {
    Serial.println("Waiting MAX30102...");
    delay(500);
  }
  max30102.sensorStartCollect();

  gpsSerial.begin(GPS_BAUD);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  Serial.print("ESP32-C3 SLAVE 2 MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED");
    while (true);
  }

  esp_now_register_recv_cb(onEspNowRecv);
  Serial.println("ESP-NOW SLAVE 2 READY");
}

/* ================= LOOP ================= */
void loop()
{
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();

    bool fix = gps.location.isValid();
    double lat = gps.location.lat();
    double lon = gps.location.lng();
    uint32_t sats = gps.satellites.value();

    max30102.getHeartbeatSPO2();
    int spo2 = max30102._sHeartbeatSPO2.SPO2;
    int hr   = max30102._sHeartbeatSPO2.Heartbeat;
    bool oxValid = (spo2 > 0 && hr > 0);

    printTemplate(lastPrint, fix, lat, lon,
                  sats, oxValid, spo2, hr, imuData);
  }
}
