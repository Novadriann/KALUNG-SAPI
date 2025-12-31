#include <Wire.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>

// ================= GPS =================
#define GPS_RX 20
#define GPS_TX 21
#define GPS_BAUD 9600

TinyGPSPlus gps;
SoftwareSerial gpsSerial(GPS_RX, GPS_TX);

unsigned long lastPrint = 0;

// ================= PRINT TEMPLATE =================
void printGPS(unsigned long t, bool fix,
              double lat, double lon,
              double alt, double spd,
              uint32_t sats) {

  Serial.println("\n========== GPS DATA ==========");
  Serial.print("T(ms)       : "); Serial.println(t);
  Serial.print("Fix         : "); Serial.println(fix ? "OK" : "NO FIX");
  Serial.print("Satellites  : "); Serial.println(sats);
  Serial.print("Latitude   : "); Serial.println(lat, 6);
  Serial.print("Longitude  : "); Serial.println(lon, 6);
  Serial.print("Altitude m : "); Serial.println(alt, 2);
  Serial.print("Speed km/h : "); Serial.println(spd, 2);
  Serial.println("==============================");
}

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(GPS_BAUD);

  Serial.println("GPS Reader Initialized...");
}

void loop() {
  // Baca data GPS
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  // Print setiap 1 detik
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();

    bool fix = gps.location.isValid();
    double lat = gps.location.lat();
    double lon = gps.location.lng();
    double alt = gps.altitude.meters();
    double spd = gps.speed.kmph();
    uint32_t sats = gps.satellites.value();

    printGPS(lastPrint, fix, lat, lon, alt, spd, sats);
  }
}
