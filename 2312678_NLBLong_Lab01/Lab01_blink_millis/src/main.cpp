/*
 * LAB 01 - Nháy LED không chặn (non-blocking) bằng millis()
 * Board : ESP32-S3-DevKitC-1 (Wokwi)
 * Kế thừa: LED_PIN 17 giống project mẫu.
 */
#include <Arduino.h>

#define LED_PIN 17

const unsigned long BLINK_MS = 500;   // chu kỳ đổi trạng thái
unsigned long lastToggle = 0;
bool ledState = false;
unsigned long blinkCount = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Serial.println("LAB 01 - Blink khong dung delay()");
}

void loop() {
  unsigned long now = millis();
  if (now - lastToggle >= BLINK_MS) {      // so sánh kiểu này an toàn khi millis() tràn số
    lastToggle = now;
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    if (ledState) blinkCount++;
    Serial.printf("[%7lu ms] LED %s | so lan nhay: %lu\n", now, ledState ? "BAT" : "TAT", blinkCount);
  }
  // Vòng loop vẫn rảnh để làm việc khác (đọc nút, cảm biến...)
}
