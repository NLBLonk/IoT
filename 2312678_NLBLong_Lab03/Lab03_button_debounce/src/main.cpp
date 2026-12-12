/*
 * LAB 03 - Nút nhấn bật/tắt LED có chống dội (debounce)
 * Nút: GPIO4 (INPUT_PULLUP, nhấn = LOW). LED: GPIO17.
 */
#include <Arduino.h>

#define LED_PIN 17
#define BTN_PIN 4
const unsigned long DEBOUNCE_MS = 40;

bool ledState = false;
int stableState = HIGH;        // trạng thái đã ổn định
int lastReading = HIGH;        // lần đọc thô trước
unsigned long lastChange = 0;
unsigned int pressCount = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  Serial.println("LAB 03 - Nhan nut de dao trang thai LED");
}

void loop() {
  int reading = digitalRead(BTN_PIN);
  if (reading != lastReading) {          // tín hiệu vừa thay đổi -> bắt đầu đếm thời gian
    lastChange = millis();
    lastReading = reading;
  }
  if (millis() - lastChange > DEBOUNCE_MS && reading != stableState) {
    stableState = reading;
    if (stableState == LOW) {            // cạnh xuống = vừa nhấn
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
      pressCount++;
      Serial.printf("Nhan lan %u -> LED %s\n", pressCount, ledState ? "BAT" : "TAT");
    }
  }
}
