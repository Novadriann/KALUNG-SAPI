#include <Arduino.h>

/* ===== PIN DEFINISI ===== */
#define LORA_RX   16
#define LORA_TX   17
#define LORA_AUX  4

HardwareSerial loraSerial(2);

/* ===== STRUCT DATA ===== */
struct LoRaPacket {
  uint32_t packetId;
  float temperature;
  float humidity;
  int16_t heartRate;
  uint8_t status;
};

LoRaPacket rxData;

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LORA_AUX, INPUT);

  loraSerial.begin(9600, SERIAL_8N1, LORA_RX, LORA_TX);

  Serial.println("LoRa RECEIVER (STRUCT MODE)");
}

void loop() {
  if (loraSerial.available() >= sizeof(rxData)) {

    loraSerial.readBytes((uint8_t*)&rxData, sizeof(rxData));

    Serial.println("===== DATA DITERIMA =====");
    Serial.print("Packet ID   : "); Serial.println(rxData.packetId);
    Serial.print("Temperature : "); Serial.println(rxData.temperature);
    Serial.print("Humidity    : "); Serial.println(rxData.humidity);
    Serial.print("Heart Rate  : "); Serial.println(rxData.heartRate);
    Serial.print("Status      : "); Serial.println(rxData.status);
    Serial.println("=========================");
  }
}
