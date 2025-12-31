// ESP32-C3 Super Mini
// MAX30102 (DFRobot SEN0518) via I2C @ GPIO8/9
// u-blox NEO-M8N via UART1 @ GPIO20/21
// Output: blok "GPS" & "OXIMETER" yang mudah dibaca (setiap ~1 detik)

#include <Wire.h>
#include "DFRobot_BloodOxygen_S.h"
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>

// ---------- Konfigurasi Pin ----------
#define I2C_SDA       8
#define I2C_SCL       9
#define I2C_ADDRESS   0x57

#define GPS_UART_NUM  1
#define GPS_RX_PIN    20   // MCU RX1  ← GPS TX
#define GPS_TX_PIN    21   // MCU TX1  → GPS RX
#define GPS_BAUD      9600

// ---------- Objek ----------
DFRobot_BloodOxygen_S_I2C max30102(&Wire, I2C_ADDRESS);
TinyGPSPlus gps;
HardwareSerial GPS(GPS_UART_NUM);

// ---------- Timing ----------
unsigned long lastPrint = 0;
const unsigned long PRINT_INTERVAL_MS = 1000;

// ---------- Helper ----------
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

void printPretty() {
  // ---- GPS ----
  bool fix      = gps.location.isValid();
  String latStr = formatDouble(fix ? gps.location.lat() : NAN, 6);
  String lonStr = formatDouble(fix ? gps.location.lng() : NAN, 6);
  String altStr = formatDouble(gps.altitude.isValid() ? gps.altitude.meters() : NAN, 2);
  String spdStr = formatDouble(gps.speed.isValid() ? gps.speed.kmph() : NAN, 2);
  uint32_t sats = gps.satellites.isValid() ? gps.satellites.value() : 0;
  String tStr   = formatTimeUTC();

  // ---- Oximeter ----
  // Catatan: library update HR/SpO2 nyata ~4 detik sekali
  max30102.getHeartbeatSPO2();
  int   spo2  = max30102._sHeartbeatSPO2.SPO2;       // -1 = belum valid
  int   hr    = max30102._sHeartbeatSPO2.Heartbeat;  // -1 = belum valid
  float tempC = max30102.getTemperature_C();

  // ---- Cetak blok rapi ----
  Serial.println();
  Serial.println("========== DATA ==========");
  // Waktu sistem (ms sejak boot) untuk referensi
  Serial.print("T(ms): "); Serial.println(millis());

  Serial.println("[GPS]");
  Serial.print("  Fix        : ");
  Serial.println(fix ? "OK" : "NO FIX");
  Serial.print("  Satellites : ");
  Serial.println(sats);
  Serial.print("  Time (UTC) : ");
  Serial.println(tStr);
  Serial.print("  Latitude   : "); Serial.println(latStr);
  Serial.print("  Longitude  : "); Serial.println(lonStr);
  Serial.print("  Altitude m : "); Serial.println(altStr);
  Serial.print("  Speed km/h : "); Serial.println(spdStr);

  Serial.println("[OXIMETER]");
  Serial.print("  SpO2 %     : ");
  if (spo2 < 0) Serial.println("N/A (menganalisis…)");
  else          Serial.println(spo2);

  Serial.print("  HR bpm     : ");
  if (hr < 0)   Serial.println("N/A (menganalisis…)");
  else          Serial.println(hr);

  Serial.print("  Temp C     : ");
  Serial.println(String(tempC, 2));

  Serial.println("==========================");
}

void setup() {
  Serial.begin(115200);
  delay(100);

  // I2C oksimeter
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.println("Init MAX30102...");
  while (!max30102.begin()) {
    Serial.println("Init gagal. Cek wiring, alamat 0x57, dan switch I2C pada modul.");
    delay(1000);
  }
  max30102.sensorStartCollect();
  Serial.println("MAX30102 OK. Letakkan jari stabil & tutupi dari cahaya.");

  // UART1 GPS
  Serial.println("Init GPS (UART1)...");
  GPS.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  Serial.println("GPS start @9600 bps.");
  Serial.println("Menunggu data… (GPS butuh langit terbuka; SpO2/HR ~4-10 dtk).");
}

void loop() {
  // Feed parser GPS
  while (GPS.available()) {
    gps.encode(GPS.read());
  }

  // Cetak blok rapi tiap 1 detik
  unsigned long now = millis();
  if (now - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = now;
    printPretty();
  }

  delay(3);
}