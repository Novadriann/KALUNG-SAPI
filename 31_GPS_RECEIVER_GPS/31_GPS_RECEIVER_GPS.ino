#include <Arduino.h>

/* ===== LORA ===== */
#define LORA_RX 16
#define LORA_TX 17
#define LORA_AUX 4

HardwareSerial loraSerial(2);

/* ===== PACKET ===== */
typedef struct __attribute__((packed)) {
  uint8_t  h1;
  uint8_t  h2;
  uint8_t  fix;
  uint8_t  satellites;
  int32_t  lat_e7;
  int32_t  lon_e7;
} gps_packet_t;

gps_packet_t pkt;

void setup() {
  Serial.begin(115200);
  pinMode(LORA_AUX, INPUT);
  loraSerial.begin(9600, SERIAL_8N1, LORA_RX, LORA_TX);
  Serial.println("LoRa GPS RECEIVER READY (SYNC)");
}

void loop() {
  while (loraSerial.available() >= sizeof(pkt)) {

    // cari header
    if (loraSerial.read() != 0xAA) continue;
    if (loraSerial.read() != 0x55) continue;

    // baca sisa struct
    loraSerial.readBytes(
      ((uint8_t*)&pkt) + 2,
      sizeof(pkt) - 2
    );

    double lat = pkt.lat_e7 / 1e7;
    double lon = pkt.lon_e7 / 1e7;

    Serial.println("\n[GPS RX]");
    Serial.print("Fix        : "); Serial.println(pkt.fix ? "OK" : "NO");
    Serial.print("Satellites : "); Serial.println(pkt.satellites);
    Serial.print("Latitude   : "); Serial.println(lat, 7);
    Serial.print("Longitude  : "); Serial.println(lon, 7);
  }
}
