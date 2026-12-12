/*
 * LAB 08 - Bài tập mở rộng 3: Viết hàm shiftOut thủ công
 * Board: ESP32-S3-DevKitC-1 (PlatformIO + Wokwi).
 * DS = GPIO11, SHCP = GPIO12, STCP = GPIO10; nút FX = GPIO4, INPUT_PULLUP.
 * Một IC, Q0..Q7 nối A1..A8 của bar1, giữ mạch bài gốc.
 * Tự đưa từng bit lên DS và tạo xung clock, không gọi shiftOut() có sẵn.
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

// Dịch đúng 8 bit. Dữ liệu được đặt trước cạnh lên của clock.
// Hỗ trợ cả MSBFIRST và LSBFIRST như hàm Arduino.
void shiftOutManual(uint8_t dataPin, uint8_t clockPin,
                    uint8_t bitOrder, uint8_t value) {
  digitalWrite(clockPin, LOW);
  for (uint8_t i = 0; i < 8; ++i) {
    const uint8_t bitIndex = (bitOrder == LSBFIRST) ? i : (7 - i);
    digitalWrite(dataPin, (value >> bitIndex) & 1u);
    delayMicroseconds(1);  // Thời gian thiết lập dữ liệu trước xung clock.
    digitalWrite(clockPin, HIGH);
    delayMicroseconds(1);
    digitalWrite(clockPin, LOW);
  }
}

void write595(uint8_t value) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOutManual(DATA_PIN, CLOCK_PIN, MSBFIRST, value);
  digitalWrite(LATCH_PIN, HIGH);  // Chốt cả 8 ngõ ra cùng lúc.
}

uint8_t nextPattern() {
  uint8_t value = 0;
  switch (effect) {
    case 0: {
      const uint8_t pos = (step < 8) ? step : 14 - step;
      value = uint32_t(1) << pos;
      step = (step + 1) % 14;
      break;
    }
    case 1:
      value = step;
      step = (step + 1u) & 0xFFu;
      break;
    case 2:
      // Dùng toán hạng 32 bit để dịch được cả mức đầy 8 LED.
      value = (uint32_t(1) << step) - 1u;
      step = (step + 1) % 9;
      break;
    case 3:
      value = step ? 0xAAu : 0x55u;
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
  Serial.printf("LAB 08 - Mo rong 3 | Hieu ung: %s\r\n", EFFECT_NAME[effect]);
}

void loop() {
  const uint32_t now = millis();
  updateButton(now);
  if (uint32_t(now - lastFrame) < FRAME_MS) return;
  lastFrame = now;
  write595(nextPattern());
}
