// ================= LORA RECEIVER ESP32 V4 =================

// ===== PIN SESUAI WIRING KAMU =====
#define LORA_RX_PIN   16   // TX LoRa -> RX ESP32
#define LORA_TX_PIN   17   // RX LoRa -> TX ESP32
#define LORA_AUX_PIN  4
#define LORA_M0_PIN   5
#define LORA_M1_PIN   18

String rxLine = "";

void setup() {
  Serial.begin(9600);
  delay(500);

  pinMode(LORA_M0_PIN, OUTPUT);
  pinMode(LORA_M1_PIN, OUTPUT);
  pinMode(LORA_AUX_PIN, INPUT);

  // ===== NORMAL MODE =====
  digitalWrite(LORA_M0_PIN, LOW);
  digitalWrite(LORA_M1_PIN, LOW);

  // UART2
  Serial2.begin(9600, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);

  Serial.println("=================================");
  Serial.println("LoRa RECEIVER ESP32 v4 READY");
  Serial.println("Menunggu data dari TX...");
  Serial.println("=================================");
}

void loop() {
  while (Serial2.available()) {
    char c = Serial2.read();

    if (c == '\n') {
      processPacket(rxLine);
      rxLine = "";
    } else {
      rxLine += c;
    }
  }
}

// ================= PARSE DATA =================
void processPacket(String data) {
  data.trim();

  if (!data.startsWith("DATA")) return;

  unsigned long t;
  int fix, sats, spo2, hr;
  float lat, lon, alt, spd, tempC;

  sscanf(data.c_str(),
         "DATA,%lu,%d,%f,%f,%f,%f,%d,%d,%d,%f",
         &t, &fix, &lat, &lon, &alt, &spd,
         &sats, &spo2, &hr, &tempC);

  Serial.println();
  Serial.println("========== DATA ==========");
  Serial.print("T(ms): "); Serial.println(t);

  // ===== GPS =====
  Serial.println("[GPS]");
  Serial.print("  Fix        : "); Serial.println(fix ? "OK" : "NO FIX");
  Serial.print("  Satellites : "); Serial.println(sats);
  Serial.print("  Latitude   : "); Serial.println(lat, 6);
  Serial.print("  Longitude  : "); Serial.println(lon, 6);
  Serial.print("  Altitude m : "); Serial.println(alt, 2);
  Serial.print("  Speed km/h : "); Serial.println(spd, 2);

  // ===== OXIMETER =====
  Serial.println("[OXIMETER]");
  Serial.print("  SpO2 %     : ");
  if (spo2 < 0) Serial.println("Menganalisis...");
  else Serial.println(spo2);

  Serial.print("  HR bpm     : ");
  if (hr < 0) Serial.println("Menganalisis...");
  else Serial.println(hr);

  Serial.print("  Temp C     : ");
  Serial.println(tempC, 2);

  Serial.println("==========================");
}
