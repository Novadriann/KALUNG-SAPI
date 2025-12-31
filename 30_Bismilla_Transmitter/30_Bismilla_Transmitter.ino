#include <Arduino.h>
#include <SoftwareSerial.h>

/* ===== PIN DEFINISI ===== */
#define LORA_RX   3
#define LORA_TX   4
// M0 & M1 sudah ke GND (NORMAL mode)

/* ===== SOFTWARE SERIAL ===== */
SoftwareSerial loraSerial(LORA_RX, LORA_TX);

/* ===== STRUCT DATA ===== */
struct LoRaPacket {
  uint32_t packetId;
  float temperature;
  float humidity;
  int16_t heartRate;
  uint8_t status;
};

LoRaPacket txData;
uint32_t counter = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  loraSerial.begin(9600);

  Serial.println("LoRa TRANSMITTER (STRUCT MODE)");
}

void loop() {
  txData.packetId   = counter++;
  txData.temperature = 29.75;
  txData.humidity    = 68.2;
  txData.heartRate   = 78;
  txData.status      = 1;

  // Kirim data binary struct
  loraSerial.write((uint8_t*)&txData, sizeof(txData));

  Serial.println("Struct data sent");

  delay(100);
}
