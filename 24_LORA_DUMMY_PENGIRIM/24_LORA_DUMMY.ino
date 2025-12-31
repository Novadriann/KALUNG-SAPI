// =======================================================
// ESP32-C3 Super Mini
// LoRa EBYTE E220-900T22D
// Dummy TX Only
// =======================================================

// -------- PIN DEFINISI (SESUAI WIRING) --------
#define LORA_RX_PIN   3    // RX MCU  <- TXD LoRa
#define LORA_TX_PIN   4    // TX MCU  -> RXD LoRa
#define LORA_M0_PIN   5
#define LORA_M1_PIN   10
#define LORA_AUX_PIN  1

// -------- TIMER --------
unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL = 1000; // 1 detik

// -------- FUNGSI TUNGGU AUX --------
void loraWaitReady() {
  unsigned long start = millis();
  while (digitalRead(LORA_AUX_PIN) == LOW) {
    if (millis() - start > 1000) break; // timeout 1 detik
  }
}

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

  // -------- UART1 UNTUK LoRa --------
  Serial1.begin(9600, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);

  Serial.println("ESP32-C3 LoRa Dummy TX READY");
}

void loop() {
  if (millis() - lastSend >= SEND_INTERVAL) {
    lastSend = millis();

    String dummyMsg = "HELLO_LORA_FROM_ESP32_C3";

    loraWaitReady();
    Serial1.println(dummyMsg);

    Serial.print("TX -> ");
    Serial.println(dummyMsg);
  }
}

