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

// ---------- PIN LoRa E220 (tidak pakai GPIO 20 & 21) ----------
#define LORA_RX_PIN    3   // E220 TXD -> GPIO3 (RX MCU)
#define LORA_TX_PIN    4   // E220 RXD -> GPIO4 (TX MCU)
#define LORA_M0_PIN    5   // M0 -> GPIO5 (D3/A3)
#define LORA_M1_PIN    10  // M1 -> GPIO10 (D10/MOSI)
#define LORA_AUX_PIN   1   // AUX -> GPIO1 (D1/ADC1-1)

// ---------- OBJEK SENSOR ----------
DFRobot_BloodOxygen_S_I2C max30102(&Wire, I2C_ADDRESS);
TinyGPSPlus gps;

// GPS pakai SoftwareSerial (sudah dari kode kamu)
SoftwareSerial gpsSerial(GPS_RX_PIN, GPS_TX_PIN);  // RX, TX

// LoRa E220 pakai SoftwareSerial juga
SoftwareSerial loraSerial(LORA_RX_PIN, LORA_TX_PIN); // RX, TX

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
  if (len == sizeof(imuData)) {
    memcpy(&imuData, incomingData, sizeof(imuData));
    Serial.println("📩 Data ESP-NOW diterima!");
  } else {
    Serial.print("📩 Data ESP-NOW ukuran tidak sesuai: ");
    Serial.println(len);
  }
}

// ---------- HELPER LORA ----------
void loraWaitReady() {
  // Tunggu AUX HIGH (modul idle) dengan timeout
  unsigned long start = millis();
  while (digitalRead(LORA_AUX_PIN) == LOW) {
    if (millis() - start > 1000) { // 1 detik timeout
      break;
    }
    delay(1);
  }
}

// CETAK DATA KE SERIAL
void printPretty(bool fix,
                 double lat, double lon, double alt, double spd,
                 uint32_t sats, String tStr,
                 int spo2, int hr, float tempC) {
  // Format string untuk dicetak
  String latStr = formatDouble(fix ? lat : NAN, 6);
  String lonStr = formatDouble(fix ? lon : NAN, 6);
  String altStr = formatDouble(gps.altitude.isValid() ? alt : NAN, 2);
  String spdStr = formatDouble(gps.speed.isValid() ? spd : NAN, 2);

  Serial.println();
  Serial.println("========== DATA ==========");
  Serial.print("T(ms): "); Serial.println(millis());

  // ========== ESP-NOW / IMU ==========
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
  Serial.println("[GPS]");
  Serial.print("  Fix        : "); Serial.println(fix ? "OK" : "NO FIX");
  Serial.print("  Satellites : "); Serial.println(sats);
  Serial.print("  Time (UTC) : "); Serial.println(tStr);
  Serial.print("  Latitude   : "); Serial.println(latStr);
  Serial.print("  Longitude  : "); Serial.println(lonStr);
  Serial.print("  Altitude m : "); Serial.println(altStr);
  Serial.print("  Speed km/h : "); Serial.println(spdStr);

  // ========== OXIMETER ==========
  Serial.println("[OXIMETER]");
  Serial.print("  SpO2 %     : ");
  if (spo2 < 0) Serial.println("N/A (menganalisis…)"); else Serial.println(spo2);

  Serial.print("  HR bpm     : ");
  if (hr < 0) Serial.println("N/A (menganalisis…)"); else Serial.println(hr);

  Serial.print("  Temp C     : ");
  Serial.println(String(tempC, 2));

  Serial.println("==========================");
}

// KIRIM DATA KE LoRa E220 (FORMAT SATU BARIS CSV)
void sendLoRaPacket(bool fix,
                    double lat, double lon, double alt, double spd,
                    uint32_t sats,
                    int spo2, int hr, float tempC) {
  // Bangun payload CSV: 
  // COW,<millis>,heading,roll,pitch,accelX,...,gyroZ,fix,lat,lon,alt,spd,sats,spo2,hr,tempC
  String payload = "COW,";
  payload += millis();               payload += ',';

  // IMU (dari ESP-NOW)
  payload += String(imuData.heading, 2); payload += ',';
  payload += String(imuData.roll, 2);    payload += ',';
  payload += String(imuData.pitch, 2);   payload += ',';
  payload += String(imuData.accelX, 3);  payload += ',';
  payload += String(imuData.accelY, 3);  payload += ',';
  payload += String(imuData.accelZ, 3);  payload += ',';
  payload += String(imuData.gyroX, 3);   payload += ',';
  payload += String(imuData.gyroY, 3);   payload += ',';
  payload += String(imuData.gyroZ, 3);   payload += ',';

  // GPS
  payload += (fix ? "1" : "0");      payload += ',';    // flag fix
  payload += String(lat, 6);         payload += ',';
  payload += String(lon, 6);         payload += ',';
  payload += String(alt, 2);         payload += ',';
  payload += String(spd, 2);         payload += ',';
  payload += String(sats);           payload += ',';

  // Oximeter
  payload += String(spo2);           payload += ',';
  payload += String(hr);             payload += ',';
  payload += String(tempC, 2);

  // Tunggu modul siap lalu kirim
  loraWaitReady();
  loraSerial.println(payload);

  // Debug
  Serial.print("📡 LoRa TX: ");
  Serial.println(payload);
}

// ---------- SETUP ----------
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

  // ---------- LoRa E220 ----------
  pinMode(LORA_M0_PIN, OUTPUT);
  pinMode(LORA_M1_PIN, OUTPUT);
  pinMode(LORA_AUX_PIN, INPUT);

  // Normal mode: M0 = LOW, M1 = LOW
  digitalWrite(LORA_M0_PIN, LOW);
  digitalWrite(LORA_M1_PIN, LOW);

  loraSerial.begin(9600); // sesuaikan dengan baud LoRa (default 9600)
  Serial.println("LoRa E220 (SoftwareSerial @ pin 3 RX, 4 TX) start @9600 bps.");

  // ---------- ESP-NOW ----------
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ Gagal inisialisasi ESP-NOW!");
    while (true);
  }

  esp_now_register_recv_cb(OnDataRecv);

  Serial.println("✅ ESP-NOW Receiver aktif!");
  Serial.println("Menunggu data… (GPS butuh langit terbuka, SpO2 ~4-10 dtk)");
}

// ---------- LOOP ----------
void loop() {
  // Feed parser GPS
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  // Cetak data + kirim LoRa tiap 1 detik
  unsigned long now = millis();
  if (now - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = now;

    // --- GPS ---
    bool fix       = gps.location.isValid();
    double lat     = gps.location.lat();
    double lon     = gps.location.lng();
    double alt     = gps.altitude.meters();
    double spd     = gps.speed.kmph();
    uint32_t sats  = gps.satellites.isValid() ? gps.satellites.value() : 0;
    String tStr    = formatTimeUTC();

    // --- Oximeter ---
    max30102.getHeartbeatSPO2();
    int   spo2  = max30102._sHeartbeatSPO2.SPO2;
    int   hr    = max30102._sHeartbeatSPO2.Heartbeat;
    float tempC = max30102.getTemperature_C();

    // Cetak lokal (debug)
    printPretty(fix, lat, lon, alt, spd, sats, tStr, spo2, hr, tempC);

    // Kirim ke LoRa receiver
    sendLoRaPacket(fix, lat, lon, alt, spd, sats, spo2, hr, tempC);
  }

  delay(3);
}
