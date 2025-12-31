#include <Arduino.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>

/* ===== GPS ===== */
#define GPS_RX 20
#define GPS_TX 21
#define GPS_BAUD 9600

/* ===== LORA ===== */
#define LORA_RX 3
#define LORA_TX 4

SoftwareSerial gpsSerial(GPS_RX, GPS_TX);
SoftwareSerial loraSerial(LORA_RX, LORA_TX);
TinyGPSPlus gps;

/* ===== PACKET ===== */
typedef struct __attribute__((packed)) {
  uint8_t  h1;        // 0xAA
  uint8_t  h2;        // 0x55
  uint8_t  fix;
  uint8_t  satellites;
  int32_t  lat_e7;
  int32_t  lon_e7;
} gps_packet_t;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(GPS_BAUD);
  loraSerial.begin(9600);
  Serial.println("GPS → LoRa TRANSMITTER READY");
}

void loop() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  static unsigned long lastSend = 0;
  if (millis() - lastSend < 500) return;
  lastSend = millis();

  if (!gps.location.isValid()) return;

  gps_packet_t pkt;
  pkt.h1 = 0xAA;
  pkt.h2 = 0x55;
  pkt.fix = 1;
  pkt.satellites = gps.satellites.value();
  pkt.lat_e7 = (int32_t)(gps.location.lat() * 1e7);
  pkt.lon_e7 = (int32_t)(gps.location.lng() * 1e7);

  loraSerial.write((uint8_t*)&pkt, sizeof(pkt));

  Serial.println("\n[GPS TX]");
  Serial.println(pkt.lat_e7 / 1e7, 7);
  Serial.println(pkt.lon_e7 / 1e7, 7);
}
