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

/* ================= IMU STRUCT ================= */
typedef struct {
  float ax;
  float ay;
  float az;
  float gx;
  float gy;
  float gz;
} imu_data_t;

imu_data_t imuData;
volatile bool imuReceived = false;

unsigned long lastPrint = 0;

/* ================= ESP-NOW RECEIVE CALLBACK (ESP32 CORE 3.x) ================= */
void onEspNowRecv(const esp_now_recv_info_t *info,
                  const uint8_t *incomingData,
                  int len)
{
  if (len == sizeof(imu_data_t)) {
    memcpy(&imuData, incomingData, sizeof(imu_data_t));
    imuReceived = true;
  }
}

/* ================= PRINT TEMPLATE ================= */
void printTemplate(unsigned long t, bool fix,
                   double lat, double lon, double alt, double spd,
                   uint32_t sats,
                   int spo2, int hr, float temp,
                   imu_data_t imu)
{
  Serial.println("\n========== DATA ==========");
  Serial.print("T(ms): "); Serial.println(t);

  Serial.println("\n[GPS]");
  Serial.print("  Fix        : "); Serial.println(fix ? "OK" : "NO FIX");
  Serial.print("  Satellites : "); Serial.println(sats);
  Serial.print("  Latitude   : "); Serial.println(lat, 6);
  Serial.print("  Longitude  : "); Serial.println(lon, 6);
  Serial.print("  Altitude m : "); Serial.println(alt, 2);
  Serial.print("  Speed km/h : "); Serial.println(spd, 2);

  Serial.println("\n[OXIMETER]");
  Serial.print("  SpO2 %     : "); Serial.println(spo2);
  Serial.print("  HR bpm     : "); Serial.println(hr);
  Serial.print("  Temp C     : "); Serial.println(temp, 2);

  Serial.println("\n[IMU]");
  Serial.print("  AX: "); Serial.println(imu.ax, 3);
  Serial.print("  AY: "); Serial.println(imu.ay, 3);
  Serial.print("  AZ: "); Serial.println(imu.az, 3);
  Serial.print("  GX: "); Serial.println(imu.gx, 3);
  Serial.print("  GY: "); Serial.println(imu.gy, 3);
  Serial.print("  GZ: "); Serial.println(imu.gz, 3);

  Serial.println("==========================");
}

/* ================= SETUP ================= */
void setup()
{
  Serial.begin(115200);
  delay(1000);

  /* ===== I2C & Oximeter ===== */
  Wire.begin(I2C_SDA, I2C_SCL);
  while (!max30102.begin()) {
    Serial.println("Waiting MAX30102...");
    delay(500);
  }
  max30102.sensorStartCollect();

  /* ===== GPS ===== */
  gpsSerial.begin(GPS_BAUD);

  /* ===== WiFi & ESP-NOW ===== */
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  // 🔹 PRINT MAC ADDRESS SLAVE
  Serial.print("ESP32-C3 SLAVE MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED");
    while (true);
  }

  esp_now_register_recv_cb(onEspNowRecv);

  Serial.println("ESP-NOW SLAVE READY");
}

/* ================= LOOP ================= */
void loop()
{
  /* ===== Decode GPS ===== */
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  /* ===== Print tiap 1 detik ===== */
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();

    bool fix = gps.location.isValid();
    double lat = gps.location.lat();
    double lon = gps.location.lng();
    double alt = gps.altitude.meters();
    double spd = gps.speed.kmph();
    uint32_t sats = gps.satellites.value();

    max30102.getHeartbeatSPO2();
    int spo2 = max30102._sHeartbeatSPO2.SPO2;
    int hr   = max30102._sHeartbeatSPO2.Heartbeat;
    float temp = max30102.getTemperature_C();

    printTemplate(lastPrint, fix, lat, lon, alt, spd,
                  sats, spo2, hr, temp, imuData);
  }
}
