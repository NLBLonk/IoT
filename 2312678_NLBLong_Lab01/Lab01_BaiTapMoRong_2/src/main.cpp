/*
 * LAB 01 - BÀI MỞ RỘNG 2
 * Nội dung: Nháy mã SOS (... --- ...) và lặp lại.
 * Board   : ESP32-S3-DevKitC-1 (Wokwi).
 * LED     : GPIO17, nối qua điện trở 220 ohm.
 * Phương pháp: Dùng millis(), không dùng delay().
 * Tín hiệu: Chấm 200 ms; gạch 600 ms.
 */
#include <Arduino.h>

#define LED_PIN 17

// Các bước xen kẽ: BẬT, TẮT, BẬT, TẮT...
const unsigned long durations[] = {
  200, 200, 200, 200, 200, 600,   // S: ...
  600, 200, 600, 200, 600, 600,   // O: ---
  200, 200, 200, 200, 200, 1400   // S: ... rồi nghỉ
};

const unsigned int STEP_COUNT =
    sizeof(durations) / sizeof(durations[0]);

unsigned int stepIndex = 0;
unsigned long lastChange = 0;
unsigned long sosCount = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);  // Bắt đầu chấm đầu tiên
  lastChange = millis();

  Serial.println("BAI 2 - Nhay SOS khong dung delay()");
}

void loop() {
  unsigned long now = millis();

  if (now - lastChange >= durations[stepIndex]) {
    lastChange = now;
    stepIndex++;

    if (stepIndex >= STEP_COUNT) {
      stepIndex = 0;
      sosCount++;

      Serial.printf(
        "Da hoan thanh %lu lan SOS\r\n", sosCount
      );
    }

    bool ledState = (stepIndex % 2 == 0);
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    Serial.printf(
      "[%7lu ms] LED %s | buoc SOS: %u/%u\r\n",
      now,
      ledState ? "BAT" : "TAT",
      stepIndex + 1,
      STEP_COUNT
    );
  }
}