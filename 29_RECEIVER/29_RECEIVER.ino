#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

/* ===== SAMPLE DATA (TETAP ADA) ===== */
typedef struct {
  uint32_t seq;
  float yaw;
  float pitch;
  float roll;
} imu_packet_t;

/* ===== BATCH CONFIG (HARUS SAMA DENGAN MASTER) ===== */
#define BATCH_SIZE 10   // samakan dengan master

typedef struct {
  uint32_t seq_start;
  uint8_t  count;
  imu_packet_t sample[BATCH_SIZE];
} imu_batch_t;

/* ===== RING BUFFER (MENYIMPAN BATCH) ===== */
#define RING_SIZE 8     // batch buffer (tidak perlu besar)
imu_batch_t ringBuf[RING_SIZE];
volatile uint8_t head = 0, tail = 0;

bool ringPush(const imu_batch_t &pkt) {
  uint8_t next = (head + 1) % RING_SIZE;
  if (next == tail) return false; // penuh
  ringBuf[head] = pkt;
  head = next;
  return true;
}

bool ringPop(imu_batch_t &pkt) {
  if (head == tail) return false; // kosong
  pkt = ringBuf[tail];
  tail = (tail + 1) % RING_SIZE;
  return true;
}

/* ===== RX CALLBACK ===== */
void onRecv(const esp_now_recv_info_t *info,
            const uint8_t *data,
            int len)
{
  // validasi panjang payload
  if (len != sizeof(imu_batch_t)) return;

  imu_batch_t batch;
  memcpy(&batch, data, sizeof(batch));

  // validasi isi batch
  if (batch.count == 0 || batch.count > BATCH_SIZE) return;

  ringPush(batch);
}

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.setSleep(false);

  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED");
    while (1);
  }

  esp_now_register_recv_cb(onRecv);

  Serial.println("SLAVE READY (BATCH MODE)");
}

void loop() {
  imu_batch_t batch;

  if (ringPop(batch)) {
    for (uint8_t i = 0; i < batch.count; i++) {
      uint32_t seq = batch.seq_start + i;
      imu_packet_t &s = batch.sample[i];

      Serial.printf("[RX] %lu YPR: %.2f %.2f %.2f\n",
                    seq,
                    s.yaw,
                    s.pitch,
                    s.roll);
    }
  }
}
