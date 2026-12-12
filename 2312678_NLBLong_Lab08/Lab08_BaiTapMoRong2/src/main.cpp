/*
 * LAB 08 - Bài tập mở rộng 2: Hiển thị biến trở dạng thanh VU 8 LED
 * Board: ESP32-S3-DevKitC-1 (PlatformIO + Wokwi).
 * 74HC595: DS = GPIO11, SHCP = GPIO12, STCP = GPIO10 (giữ mạch gốc).
 * Biến trở: VCC -> 3V3, GND -> GND, SIG -> GPIO1 (ADC).
 * ADC 12 bit (0..4095) chia thành 9 mức: tắt hết, rồi 1..8 LED.
 * Đọc mỗi 20 ms bằng millis(); nút FX giữ nguyên nhưng không dùng ở bài này.
 */
#include <Arduino.h>

#define DATA_PIN  11
#define CLOCK_PIN 12
#define LATCH_PIN 10
#define BTN_PIN   4
#define POT_PIN   1

uint32_t lastSample = 0;
int lastLevel = -1;

void write595(uint8_t value) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, value);
  digitalWrite(LATCH_PIN, HIGH);
}

void updateVu() {
  const uint16_t raw = analogRead(POT_PIN);
  // 9 khoảng gần bằng nhau: 0..455 -> 0 LED; 3641..4095 -> 8 LED.
  const uint8_t level = uint32_t(raw) * 9u / 4096u;
  if (level == lastLevel) return;
  lastLevel = level;
  const uint8_t pattern = (uint16_t(1) << level) - 1u;
  write595(pattern);  // Các LED sáng liên tiếp từ Q0 đến Q(level-1).
  Serial.printf("ADC: %4u | VU: %u/8 LED | HEX: 0x%02X\r\n",
                unsigned(raw), unsigned(level), unsigned(pattern));
}

void setup() {
  Serial.begin(115200);
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(POT_PIN, INPUT);
  analogReadResolution(12);
  digitalWrite(CLOCK_PIN, LOW);
  write595(0);
  Serial.println("LAB 08 - Mo rong 2: Xoay bien tro de thay doi thanh VU");
  updateVu();
  lastSample = millis();
}

void loop() {
  const uint32_t now = millis();
  if (uint32_t(now - lastSample) < 20) return;
  lastSample = now;
  updateVu();
}
