#include <Wire.h>
#include "DFRobot_BloodOxygen_S.h"

// ================= PIN I2C =================
#define I2C_SDA     8
#define I2C_SCL     9
#define I2C_ADDRESS 0x57

// ================= OBJEK SENSOR =================
DFRobot_BloodOxygen_S_I2C max30102(&Wire, I2C_ADDRESS);

// ================= TIMER =================
unsigned long lastPrint = 0;
const unsigned long PRINT_INTERVAL_MS = 1000;

void setup() {
  Serial.begin(115200);
  delay(300);

  // ---------- I2C INIT ----------
  Wire.begin(I2C_SDA, I2C_SCL);

  Serial.println("=================================");
  Serial.println("Init MAX30102 Oximeter...");
  
  while (!max30102.begin()) {
    Serial.println("MAX30102 tidak terdeteksi!");
    Serial.println("Cek wiring & alamat I2C (0x57)");
    delay(1000);
  }

  max30102.sensorStartCollect();

  Serial.println("MAX30102 siap digunakan");
  Serial.println("Letakkan jari secara stabil");
  Serial.println("Tunggu ±5–10 detik...");
  Serial.println("=================================");
}

void loop() {
  unsigned long now = millis();

  if (now - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = now;

    // Ambil data SpO2 & Heart Rate
    max30102.getHeartbeatSPO2();

    int spo2 = max30102._sHeartbeatSPO2.SPO2;
    int hr   = max30102._sHeartbeatSPO2.Heartbeat;
    float tempC = max30102.getTemperature_C();

    Serial.println("========== OXIMETER ==========");
    
    Serial.print("SpO2 (%)   : ");
    if (spo2 < 0) Serial.println("Menghitung...");
    else Serial.println(spo2);

    Serial.print("Heart Rate: ");
    if (hr < 0) Serial.println("Menghitung...");
    else Serial.print(hr), Serial.println(" bpm");

    Serial.print("Temp (C)  : ");
    Serial.println(tempC, 2);

    Serial.println("==============================");
  }

  delay(5);
}

