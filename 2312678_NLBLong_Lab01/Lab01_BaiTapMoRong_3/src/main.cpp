/*
 * LAB 01 - BÀI MỞ RỘNG 3
 * Nội dung: Hai LED nháy với chu kỳ khác nhau, độc lập.
 * Board   : ESP32-S3-DevKitC-1 (Wokwi).
 * LED đỏ  : GPIO17, qua điện trở 220 ohm.
 * LED xanh: GPIO16, qua điện trở 220 ohm.
 * LED đỏ  : Sáng 500 ms, tắt 500 ms.
 * LED xanh: Sáng 1000 ms, tắt 1000 ms.
 * Phương pháp: Dùng millis(), không dùng delay().
 */
#include <Arduino.h>

#define LED1_PIN 17  // LED đỏ
#define LED2_PIN 16  // LED xanh

const unsigned long INTERVAL1 = 500;
const unsigned long INTERVAL2 = 1000;

unsigned long lastToggle1 = 0;
unsigned long lastToggle2 = 0;

bool ledState1 = false;
bool ledState2 = false;

unsigned long blinkCount1 = 0;
unsigned long blinkCount2 = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  digitalWrite(LED1_PIN, LOW);
  digitalWrite(LED2_PIN, LOW);

  lastToggle1 = lastToggle2 = millis();

  Serial.println("BAI 3 - Hai LED nhay doc lap");
}

void loop() {
  unsigned long now = millis();

  // LED đỏ đổi trạng thái mỗi 500 ms
  if (now - lastToggle1 >= INTERVAL1) {
    lastToggle1 = now;
    ledState1 = !ledState1;

    digitalWrite(LED1_PIN, ledState1 ? HIGH : LOW);

    if (ledState1) blinkCount1++;

    Serial.printf(
      "[%7lu ms] LED DO %s | so lan nhay: %lu\r\n",
      now, ledState1 ? "BAT" : "TAT", blinkCount1
    );
  }

  // LED xanh đổi trạng thái mỗi 1000 ms
  if (now - lastToggle2 >= INTERVAL2) {
    lastToggle2 = now;
    ledState2 = !ledState2;

    digitalWrite(LED2_PIN, ledState2 ? HIGH : LOW);

    if (ledState2) blinkCount2++;
    Serial.printf(
      "[%7lu ms] LED XANH %s | so lan nhay: %lu\r\n",
      now, ledState2 ? "BAT" : "TAT", blinkCount2
    );
  }
}