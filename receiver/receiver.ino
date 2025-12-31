#include <Arduino.h>

// ---------- PIN LoRa E220 (sesuai tabelmu) ----------
#define LORA_VCC_PIN   3   // ini hanya catatan, biasanya langsung ke 3V3 board
#define LORA_GND_PIN   0   // catatan saja, langsung ke GND board

#define LORA_RXD       16  // E220 TXD -> GPIO16 (RX2)
#define LORA_TXD       17  // E220 RXD -> GPIO17 (TX2)
#define LORA_M0        21
#define LORA_M1        19
#define LORA_AUX       4

// UART2 untuk LoRa
HardwareSerial LoRaSerial(2); // UART2

// ---------- HELPER: tunggu AUX HIGH ----------
void waitAuxHigh(uint16_t timeout_ms = 1000) {
  unsigned long start = millis();
  while (digitalRead(LORA_AUX) == LOW) {
    if (millis() - start > timeout_ms) {
      // timeout, keluar saja
      break;
    }
    delay(1);
  }
}

// ---------- HELPER: ambil field CSV ke-n ----------
String getField(const String &data, uint8_t index) {
  int start = 0;
  int end   = -1;
  uint8_t currentIndex = 0;

  while (currentIndex <= index) {
    start = (end == -1) ? 0 : end + 1;
    end = data.indexOf(',', start);
    if (end == -1) end = data.length();

    if (currentIndex == index) {
      return data.substring(start, end);
    }
    currentIndex++;

    if (start >= data.length()) break;
  }
  return "";
}

// ---------- PARSE & CETAK FORMAT "COW,..." ----------
void parseAndPrintCow(const String &line) {
  // Indeks field:
  // 0: "COW"
  // 1: millis
  // 2: heading
  // 3: roll
  // 4: pitch
  // 5: accelX
  // 6: accelY
  // 7: accelZ
  // 8: gyroX
  // 9: gyroY
  // 10: gyroZ
  // 11: fix (0/1)
  // 12: lat
  // 13: lon
  // 14: alt
  // 15: spd
  // 16: sats
  // 17: spo2
  // 18: hr
  // 19: tempC

  String t_ms   = getField(line, 1);
  String heading= getField(line, 2);
  String roll   = getField(line, 3);
  String pitch  = getField(line, 4);
  String accelX = getField(line, 5);
  String accelY = getField(line, 6);
  String accelZ = getField(line, 7);
  String gyroX  = getField(line, 8);
  String gyroY  = getField(line, 9);
  String gyroZ  = getField(line,10);

  String fixFlg = getField(line,11);
  String lat    = getField(line,12);
  String lon    = getField(line,13);
  String alt    = getField(line,14);
  String spd    = getField(line,15);
  String sats   = getField(line,16);

  String spo2   = getField(line,17);
  String hr     = getField(line,18);
  String tempC  = getField(line,19);

  Serial.println();
  Serial.println("===== DATA DARI LORA E220 =====");
  Serial.print("Timestamp   : "); Serial.println(t_ms);
  Serial.println("[IMU / ESP-NOW]");
  Serial.print("  Heading   : "); Serial.println(heading);
  Serial.print("  Roll      : "); Serial.println(roll);
  Serial.print("  Pitch     : "); Serial.println(pitch);
  Serial.print("  AccelX    : "); Serial.println(accelX);
  Serial.print("  AccelY    : "); Serial.println(accelY);
  Serial.print("  AccelZ    : "); Serial.println(accelZ);
  Serial.print("  GyroX     : "); Serial.println(gyroX);
  Serial.print("  GyroY     : "); Serial.println(gyroY);
  Serial.print("  GyroZ     : "); Serial.println(gyroZ);

  Serial.println("[GPS]");
  Serial.print("  Fix       : "); Serial.println(fixFlg == "1" ? "OK" : "NO FIX");
  Serial.print("  Latitude  : "); Serial.println(lat);
  Serial.print("  Longitude : "); Serial.println(lon);
  Serial.print("  Altitude  : "); Serial.println(alt);
  Serial.print("  Speed     : "); Serial.println(spd);
  Serial.print("  Sats      : "); Serial.println(sats);

  Serial.println("[OXIMETER]");
  Serial.print("  SpO2 %    : "); Serial.println(spo2);
  Serial.print("  HR bpm    : "); Serial.println(hr);
  Serial.print("  Temp C    : "); Serial.println(tempC);
  Serial.println("================================");
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  delay(200);

  // Pin mode untuk M0, M1, AUX
  pinMode(LORA_M0, OUTPUT);
  pinMode(LORA_M1, OUTPUT);
  pinMode(LORA_AUX, INPUT);

  // Normal / Transparent mode: M0 = LOW, M1 = LOW
  digitalWrite(LORA_M0, LOW);
  digitalWrite(LORA_M1, LOW);

  // Inisialisasi UART2
  // Format: LoRaSerial.begin(baud, config, RXpin, TXpin)
  LoRaSerial.begin(9600, SERIAL_8N1, LORA_RXD, LORA_TXD);

  Serial.println("LoRa E220 Receiver @UART2 (RX=16, TX=17)");
  Serial.println("Menunggu data dari modul 'leher'...");
}

// ---------- LOOP ----------
void loop() {
  // Baca baris dari LoraSerial
  if (LoRaSerial.available()) {
    // Tunggu modul idle (opsional, lebih penting saat kirim)
    waitAuxHigh();

    String line = LoRaSerial.readStringUntil('\n');
    line.trim();

    if (line.length() > 0) {
      Serial.print("RAW LoRa RX: ");
      Serial.println(line);

      // Kalau format sesuai "COW,..." dari modul leher, parse
      if (line.startsWith("COW,")) {
        parseAndPrintCow(line);
      }
    }
  }

  // kecilkan beban CPU
  delay(5);
}
