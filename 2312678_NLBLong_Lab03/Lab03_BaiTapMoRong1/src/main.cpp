
/*
 * LAB 03 - BAI TAP MO RONG 1: QUAN SAT HIEN TUONG DOI PHIM
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LED do: GPIO17; nut BTN1: GPIO4 (INPUT_PULLUP).
 * Moi LED qua dien tro 220 ohm, chan am noi GND.
 *
 * Dat DEBOUNCE_MS = 0 de tat chong doi phan mem.
 * Bat bounce cua nut tren Wokwi (mac dinh da bat).
 * Moi lan nhan co the tao nhieu xung va doi trang thai LED.
 * Su dung millis(), khong dung delay().
 * Serial dung \r\n de hien thi so lan nhan va trang thai LED.
 */

#include <Arduino.h>

#define LED_PIN 17
#define BTN_PIN 4

const unsigned long DEBOUNCE_MS = 0;

bool ledState = false;
int stableState = HIGH;
int lastReading = HIGH;
unsigned long lastChange = 0;
unsigned int pressCount = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  digitalWrite(LED_PIN, LOW);

  Serial.print("LAB 03 - MO RONG 1: DOI PHIM\r\n");
}

void loop() {
  int reading = digitalRead(BTN_PIN);

  if (reading != lastReading) {
    lastChange = millis();
    lastReading = reading;
  }

  if (millis() - lastChange >= DEBOUNCE_MS &&
      reading != stableState) {

    stableState = reading;

    if (stableState == LOW) {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
      pressCount++;

      Serial.printf("Nhan lan %u -> LED %s\r\n",
                    pressCount, ledState ? "BAT" : "TAT");
    }
  }
}
