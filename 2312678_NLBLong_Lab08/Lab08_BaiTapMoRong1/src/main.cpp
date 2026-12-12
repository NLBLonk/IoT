/*
 * LAB 08 - Bài tập mở rộng 1: Nối tầng 2 IC 74HC595, điều khiển 16 LED
 * Board: ESP32-S3-DevKitC-1 (PlatformIO + Wokwi).
 * DS = GPIO11, SHCP = GPIO12, STCP = GPIO10; nút FX = GPIO4, INPUT_PULLUP.
 * sr1:Q7S -> sr2:DS; hai IC dùng chung SHCP và STCP.
 * Bit 0..7 ra bar1, bit 8..15 ra bar2; gửi byte cao trước rồi byte thấp.
 * FX đổi 4 hiệu ứng; mỗi khung hình cách nhau 120 ms, không dùng delay().
 */
#include <Arduino.h>

#define DATA_PIN  11
#define CLOCK_PIN 12
#define LATCH_PIN 10
#define BTN_PIN   4

const uint32_t FRAME_MS = 120;
uint32_t lastFrame = 0;
uint16_t step = 0;
int effect = 0;
const char* EFFECT_NAME[] = {"Knight Rider", "Dem nhi phan", "Lam day", "Nhap nhay"};

void write595(uint16_t value) {
  digitalWrite(LATCH_PIN, LOW);
  // Byte gửi trước được đẩy qua sr1 sang IC ở xa (sr2).
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, uint8_t(value >> 8));
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, uint8_t(value & 0xFFu));
  digitalWrite(LATCH_PIN, HIGH);  // Chốt đồng thời cả 16 ngõ ra.
}

uint16_t nextPattern() {
  uint16_t value = 0;
  switch (effect) {
    case 0: {
      const uint8_t pos = (step < 16) ? step : 30 - step;
      value = uint32_t(1) << pos;
      step = (step + 1) % 30;
      break;
    }
    case 1:
      value = step;
      step = (step + 1u) & 0xFFFFu;
      break;
    case 2:
      // Dùng toán hạng 32 bit để dịch được cả mức đầy 16 LED.
      value = (uint32_t(1) << step) - 1u;
      step = (step + 1) % 17;
      break;
    case 3:
      value = step ? 0xAAAAu : 0x5555u;
      step ^= 1u;
      break;
  }
  return value;
}

// Chỉ nhận một lần nhấn sau khi tín hiệu ổn định 50 ms.
void updateButton(uint32_t now) {
  static int lastRaw = HIGH;
  static int stable = HIGH;
  static uint32_t changedAt = 0;
  const int raw = digitalRead(BTN_PIN);
  if (raw != lastRaw) {
    lastRaw = raw;
    changedAt = now;
  }
  if (raw != stable && uint32_t(now - changedAt) >= 50) {
    stable = raw;
    if (stable == LOW) {
      effect = (effect + 1) % 4;
      step = 0;
      lastFrame = now - FRAME_MS;
      Serial.printf("Hieu ung: %s\r\n", EFFECT_NAME[effect]);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  digitalWrite(CLOCK_PIN, LOW);
  write595(0);
  lastFrame = millis();
  Serial.printf("LAB 08 - Mo rong 1 | Hieu ung: %s\r\n", EFFECT_NAME[effect]);
}

void loop() {
  const uint32_t now = millis();
  updateButton(now);
  if (uint32_t(now - lastFrame) < FRAME_MS) return;
  lastFrame = now;
  write595(nextPattern());
}
