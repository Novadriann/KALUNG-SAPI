#include <Arduino.h>
#include <WiFi.h>
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_BNO055.h>
#include <Adafruit_Sensor.h>

/* ================= I2C ================= */
#define I2C_SDA 8
#define I2C_SCL 9

Adafruit_BNO055 bno = Adafruit_BNO055(55, 0x28);

/* ================= ESP-NOW ================= */
// GANTI dengan MAC Address SLAVE
uint8_t slaveAddress[] = {0x0C, 0x4E, 0xA0, 0x4D, 0x6F, 0x34};

/* ================= DATA STRUCT (SAMA DENGAN SLAVE) ================= */
typedef struct {
  float ax;
  float ay;
  float az;
  float gx;
  float gy;
  float gz;
} imu_data_t;

imu_data_t txData;

/* ================= SEND CALLBACK (BENAR UNTUK ESP32-C3) ================= */
void onEspNowSent(const uint8_t *mac_addr,
                  esp_now_send_status_t status)
{
  Serial.print("Send to ");
  for (int i = 0; i < 6; i++) {
    Serial.printf("%02X", mac_addr[i]);
    if (i < 5) Serial.print(":");
  }

  Serial.print(" | Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "SUCCESS" : "FAILED");
}

/* ================= SETUP ================= */
void setup()
{
  Serial.begin(115200);
  delay(1000);

  /* ===== I2C ===== */
  Wire.begin(I2C_SDA, I2C_SCL);

  /* ===== BNO055 ===== */
  if (!bno.begin()) {
    Serial.println("BNO055 NOT DETECTED");
    while (1);
  }
  bno.setExtCrystalUse(true);
  Serial.println("BNO055 READY");

  /* ===== WiFi & ESP-NOW ===== */
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  Serial.print("MASTER MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED");
    while (1);
  }

  esp_now_register_send_cb(onEspNowSent);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, slaveAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("FAILED ADD PEER");
    while (1);
  }

  Serial.println("ESP-NOW MASTER READY");
}

/* ================= LOOP ================= */
void loop()
{
  sensors_event_t accel, gyro;

  bno.getEvent(&accel, Adafruit_BNO055::VECTOR_ACCELEROMETER);
  bno.getEvent(&gyro,  Adafruit_BNO055::VECTOR_GYROSCOPE);

  txData.ax = accel.acceleration.x;
  txData.ay = accel.acceleration.y;
  txData.az = accel.acceleration.z;

  txData.gx = gyro.gyro.x;
  txData.gy = gyro.gyro.y;
  txData.gz = gyro.gyro.z;

  esp_now_send(slaveAddress, (uint8_t*)&txData, sizeof(txData));

  Serial.println("\n[SENT IMU]");
  Serial.printf("A: %.3f %.3f %.3f\n", txData.ax, txData.ay, txData.az);
  Serial.printf("G: %.3f %.3f %.3f\n", txData.gx, txData.gy, txData.gz);

  delay(100);
}