#include <Wire.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include "DFRobot_BloodOxygen_S.h"

// ================= I2C MAX30102 =================
#define I2C_SDA     8
#define I2C_SCL     9
#define I2C_ADDRESS 0x57

// ================= GPS =================
#define GPS_RX_PIN  6
#define GPS_TX_PIN  7
#define GPS_BAUD    9600

// ================= LORA =================
#define LORA_RX_PIN   3
#define LORA_TX_PIN   4
#define LORA_M0_PIN   5
#define LORA_M1_PIN   10
#define LORA_AUX_PIN  1

// ================= OBJEK =================
DFRobot_BloodOxygen_S_I2C max30102(&Wire, I2C_ADDRESS);
TinyGPSPlus gps;
SoftwareSerial gpsSerial(GPS_RX_PIN, GPS_TX_PIN);

// ================= TIMER =================
unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL_MS = 1000;

// ================= HELPER =================
void loraWaitReady() {
  unsigned long start = millis();
  while (digitalRead(LORA_AUX_PIN) == LOW) {
    if (millis() - start > 1000) break;
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  delay(300);

  // I2C
  Wire.begin(I2C_SDA, I2C_SCL);

  // MAX30102
  while (!max30102.begin()) {
    Serial.println("MAX30102 gagal");
    delay(1000);
  }
  max30102.sensorStartCollect();

  // GPS
  gpsSerial.begin(GPS_BAUD);

  // LoRa
  pinMode(LORA_M0_PIN, OUTPUT);
  pinMode(LORA_M1_PIN, OUTPUT);
  pinMode(LORA_AUX_PIN, INPUT);

  digitalWrite(LORA_M0_PIN, LOW);
  digitalWrite(LORA_M1_PIN, LOW);

  Serial1.begin(9600, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);

  Serial.println("GPS + Oximeter → LoRa TX READY");
}

// ================= LOOP =================
void loop() {
  // Feed GPS
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  if (millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();

    // ===== GPS =====
    bool fix = gps.location.isValid();
    double lat = gps.location.lat();
    double lon = gps.location.lng();
    double alt = gps.altitude.meters();
    double spd = gps.speed.kmph();
    uint32_t sats = gps.satellites.value();

    // ===== OXIMETER =====
    max30102.getHeartbeatSPO2();
    int spo2 = max30102._sHeartbeatSPO2.SPO2;
    int hr   = max30102._sHeartbeatSPO2.Heartbeat;
    float tempC = max30102.getTemperature_C();

    // ===== BUILD PAYLOAD =====
    String payload = "DATA,";
    payload += millis(); payload += ",";
    payload += (fix ? "1," : "0,");
    payload += String(lat, 6) + ",";
    payload += String(lon, 6) + ",";
    payload += String(alt, 2) + ",";
    payload += String(spd, 2) + ",";
    payload += String(sats) + ",";
    payload += String(spo2) + ",";
    payload += String(hr) + ",";
    payload += String(tempC, 2);

    // ===== SEND VIA LORA =====
    loraWaitReady();
    Serial1.println(payload);

    // Debug
    Serial.println("TX -> " + payload);
  }

  delay(5);
}
