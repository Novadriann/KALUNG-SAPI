#include <Wire.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include "DFRobot_BloodOxygen_S.h"

// ================= I2C =================
#define I2C_SDA 8
#define I2C_SCL 9
#define I2C_ADDRESS 0x57

// ================= GPS =================
#define GPS_RX 21
#define GPS_TX 20
#define GPS_BAUD 9600

// ================= LORA =================
#define LORA_RX 3
#define LORA_TX 4
#define LORA_M0 5
#define LORA_M1 10
#define LORA_AUX 1

DFRobot_BloodOxygen_S_I2C max30102(&Wire, I2C_ADDRESS);
TinyGPSPlus gps;
SoftwareSerial gpsSerial(GPS_RX, GPS_TX);

unsigned long lastSend = 0;

// ================= HELPER =================
void loraWait() {
  unsigned long t = millis();
  while (digitalRead(LORA_AUX) == LOW) {
    if (millis() - t > 1000) break;
  }
}

void printTemplate(unsigned long t, bool fix,
                   double lat, double lon, double alt, double spd,
                   uint32_t sats,
                   int spo2, int hr, float temp) {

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

  Serial.println("==========================");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);

  while (!max30102.begin()) delay(500);
  max30102.sensorStartCollect();

  gpsSerial.begin(GPS_BAUD);

  pinMode(LORA_M0, OUTPUT);
  pinMode(LORA_M1, OUTPUT);
  pinMode(LORA_AUX, INPUT);
  digitalWrite(LORA_M0, LOW);
  digitalWrite(LORA_M1, LOW);

  Serial1.begin(9600, SERIAL_8N1, LORA_RX, LORA_TX);
}

void loop() {
  while (gpsSerial.available()) gps.encode(gpsSerial.read());

  if (millis() - lastSend >= 1000) {
    lastSend = millis();

    bool fix = gps.location.isValid();
    double lat = gps.location.lat();
    double lon = gps.location.lng();
    double alt = gps.altitude.meters();
    double spd = gps.speed.kmph();
    uint32_t sats = gps.satellites.value();

    max30102.getHeartbeatSPO2();
    int spo2 = max30102._sHeartbeatSPO2.SPO2;
    int hr = max30102._sHeartbeatSPO2.Heartbeat;
    float temp = max30102.getTemperature_C();

    printTemplate(lastSend, fix, lat, lon, alt, spd, sats, spo2, hr, temp);

    String payload = "DATA," + String(lastSend) + "," +
                     String(fix) + "," +
                     String(lat,6) + "," +
                     String(lon,6) + "," +
                     String(alt,2) + "," +
                     String(spd,2) + "," +
                     String(sats) + "," +
                     String(spo2) + "," +
                     String(hr) + "," +
                     String(temp,2);

    loraWait();
    Serial1.println(payload);
  }
}

