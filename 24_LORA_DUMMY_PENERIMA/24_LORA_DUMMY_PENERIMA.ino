// =======================================================
// ESP32 v4 (ESP32-WROOM-32U)
// LoRa E220-900T22D
// Receiver Dummy Message
// =======================================================

// -------- PIN DEFINISI --------
#define LORA_RX_PIN 16   // RX MCU  <- TXD LoRa
#define LORA_TX_PIN 17   // TX MCU  -> RXD LoRa
#define LORA_AUX_PIN 4
#define LORA_M0_PIN  5
#define LORA_M1_PIN  18

void setup() {
  Serial.begin(115200);
  delay(300);

  // -------- PIN MODE --------
  pinMode(LORA_M0_PIN, OUTPUT);
  pinMode(LORA_M1_PIN, OUTPUT);
  pinMode(LORA_AUX_PIN, INPUT);

  // -------- NORMAL MODE --------
  digitalWrite(LORA_M0_PIN, LOW);
  digitalWrite(LORA_M1_PIN, LOW);

  // -------- UART2 UNTUK LoRa --------
  Serial2.begin(9600, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);

  Serial.println("ESP32 v4 LoRa RECEIVER READY");
}

void loop() {
  // Jika data masuk dari LoRa
  if (Serial2.available()) {
    String received = Serial2.readStringUntil('\n');
    received.trim();

    if (received.length() > 0) {
      Serial.print("RX <- ");
      Serial.println(received);
    }
  }
}
