#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include "DFRobot_BloodOxygen_S.h"

// ---------- PIN DEFINISI ----------
#define I2C_SDA        8
#define I2C_SCL        9
#define I2C_ADDRESS    0x57
#define GPS_RX_PIN     6  // GPS TX -> MCU RX
#define GPS_TX_PIN     7  // GPS RX -> MCU TX
#define GPS_BAUD       9600

// ---------- OBJEK SENSOR ----------
DFRobot_BloodOxygen_S_I2C max30102(&Wire, I2C_ADDRESS);
TinyGPSPlus gps;
SoftwareSerial gpsSerial(GPS_RX_PIN, GPS_TX_PIN);  // RX, TX

// ---------- STRUCT UNTUK ESP-NOW ----------
typedef struct struct_message {
  float heading;
  float roll;
  float pitch;
  float accelX;
  float accelY;
  float accelZ;
  float gyroX;
  float gyroY;
  float gyroZ;
} struct_message;

struct_message imuData;

// ---------- TIMER ----------
unsigned long lastPrint = 0;
const unsigned long PRINT_INTERVAL_MS = 1000;

// ---------- FUNGSI FORMAT ----------
String formatDouble(double v, uint8_t decimals) {
  if (isnan(v)) return "N/A";
  char buf[32];
  dtostrf(v, 0, decimals, buf);
  return String(buf);
}

String formatTimeUTC() {
  if (gps.date.isValid() && gps.time.isValid()) {
    char buf[40];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d UTC",
             gps.date.year(), gps.date.month(), gps.date.day(),
             gps.time.hour(), gps.time.minute(), gps.time.second());
    return String(buf);
  }
  return "N/A";
}

// ---------- CALLBACK ESP-NOW (Versi baru) ----------
void OnDataRecv(const esp_now_recv_info *info, const uint8_t *incomingData, int len) {
  memcpy(&imuData, incomingData, sizeof(imuData));
  Serial.println("📩 Data ESP-NOW diterima!");
}

// ---------- CETAK DATA ----------
void printPretty() {
  // ========== ESP-NOW ==========
  Serial.println();
  Serial.println("========== DATA ==========");
  Serial.print("T(ms): "); Serial.println(millis());

  Serial.println("[ESP-NOW / BNO055]");
  Serial.print("  Heading : "); Serial.println(imuData.heading, 2);
  Serial.print("  Roll    : "); Serial.println(imuData.roll, 2);
  Serial.print("  Pitch   : "); Serial.println(imuData.pitch, 2);
  Serial.print("  AccelX  : "); Serial.println(imuData.accelX, 3);
  Serial.print("  AccelY  : "); Serial.println(imuData.accelY, 3);
  Serial.print("  AccelZ  : "); Serial.println(imuData.accelZ, 3);
  Serial.print("  GyroX   : "); Serial.println(imuData.gyroX, 3);
  Serial.print("  GyroY   : "); Serial.println(imuData.gyroY, 3);
  Serial.print("  GyroZ   : "); Serial.println(imuData.gyroZ, 3);

  // ========== GPS ==========
  bool fix      = gps.location.isValid();
  String latStr = formatDouble(fix ? gps.location.lat() : NAN, 6);
  String lonStr = formatDouble(fix ? gps.location.lng() : NAN, 6);
  String altStr = formatDouble(gps.altitude.isValid() ? gps.altitude.meters() : NAN, 2);
  String spdStr = formatDouble(gps.speed.isValid() ? gps.speed.kmph() : NAN, 2);
  uint32_t sats = gps.satellites.isValid() ? gps.satellites.value() : 0;
  String tStr   = formatTimeUTC();

  Serial.println("[GPS]");
  Serial.print("  Fix        : "); Serial.println(fix ? "OK" : "NO FIX");
  Serial.print("  Satellites : "); Serial.println(sats);
  Serial.print("  Time (UTC) : "); Serial.println(tStr);
  Serial.print("  Latitude   : "); Serial.println(latStr);
  Serial.print("  Longitude  : "); Serial.println(lonStr);
  Serial.print("  Altitude m : "); Serial.println(altStr);
  Serial.print("  Speed km/h : "); Serial.println(spdStr);
  

  // ========== OXIMETER ==========
  max30102.getHeartbeatSPO2();
  int   spo2  = max30102._sHeartbeatSPO2.SPO2;
  int   hr    = max30102._sHeartbeatSPO2.Heartbeat;
  float tempC = max30102.getTemperature_C();

  Serial.println("[OXIMETER]");
  Serial.print("  SpO2 %     : ");
  if (spo2 < 0) Serial.println("N/A (menganalisis…)"); else Serial.println(spo2);

  Serial.print("  HR bpm     : ");
  if (hr < 0) Serial.println("N/A (menganalisis…)"); else Serial.println(hr);

  Serial.print("  Temp C     : "); Serial.println(String(tempC, 2));

  Serial.println("==========================");
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // ---------- I2C ----------
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.println("Init MAX30102...");
  while (!max30102.begin()) {
    Serial.println("Init gagal. Cek wiring, alamat 0x57, dan switch I2C.");
    delay(1000);
  }
  max30102.sensorStartCollect();
  Serial.println("MAX30102 OK. Letakkan jari stabil & hindari cahaya luar.");

  // ---------- GPS ----------
  Serial.println("Init GPS (SoftwareSerial @ pin 6 RX, 7 TX)...");
  gpsSerial.begin(GPS_BAUD);
  Serial.println("GPS start @9600 bps.");

  // ---------- ESP-NOW ----------
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ Gagal inisialisasi ESP-NOW!");
    while (true);
  }

  // register callback (versi baru)
  esp_now_register_recv_cb(OnDataRecv);

  Serial.println("✅ ESP-NOW Receiver aktif!");
  Serial.println("Menunggu data… (GPS butuh langit terbuka, SpO2 ~4-10 dtk)");
}

void loop() {
  // Feed parser GPS
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  // Cetak data tiap 1 detik
  unsigned long now = millis();
  if (now - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = now;
    printPretty();
  }

  delay(3);
}
