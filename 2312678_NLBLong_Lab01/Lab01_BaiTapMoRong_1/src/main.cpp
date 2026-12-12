/*
 * LAB 01 - BÀI MỞ RỘNG 1
 * Nội dung: LED sáng 200 ms, tắt 800 ms và lặp lại.
 * Board   : ESP32-S3-DevKitC-1 (Wokwi).
 * LED     : GPIO17, nối qua điện trở 220 ohm.
 * Phương pháp: Dùng millis(), không dùng delay().
 * Chu kỳ  : 1000 ms; thời gian sáng chiếm 20%.
 */
#include <Arduino.h>

#define LED_PIN 17

const unsigned long ON_MS = 200;
const unsigned long OFF_MS = 800;

unsigned long lastToggle = 0;
bool ledState = false;
unsigned long blinkCount = 0;

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  lastToggle = millis();

  Serial.println("BAI 1 - LED sang 200 ms, tat 800 ms");
}

void loop() {
  unsigned long now = millis();

  // Đang sáng: chờ 200 ms; đang tắt: chờ 800 ms
  unsigned long interval = ledState ? ON_MS : OFF_MS;

  if (now - lastToggle >= interval) {
    lastToggle = now;
    ledState = !ledState;

    digitalWrite(LED_PIN, ledState ? HIGH : LOW);

    if (ledState) blinkCount++;

    Serial.printf(
      "[%7lu ms] LED %s | so lan nhay: %lu\r\n",
      now,
      ledState ? "BAT" : "TAT",
      blinkCount
    );
  }
}
