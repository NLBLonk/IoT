/*
 * LAB 03 - BAI TAP MO RONG 3: DONG GOI LOGIC THANH CLASS BUTTON
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LED do: GPIO17; nut BTN1: GPIO4 (INPUT_PULLUP).
 * LED qua dien tro 220 ohm, chan am noi GND.
 * Nut noi GPIO4 va GND.
 *
 * Nhan nut 1 lan: dao trang thai LED BAT/TAT.
 * Chong doi nut 40 ms bang millis().
 * Logic xu ly nut duoc dong goi trong class Button.
 * Giu nut khong tao nhieu lan nhan.
 * Khong dung delay().
 * Serial dung \r\n de hien thi so lan nhan va trang thai LED.
 */

#include <Arduino.h>

#define LED_PIN 17
#define BTN_PIN 4

const unsigned long DEBOUNCE_MS = 40;

// Lop Button xu ly nut nhan va chong doi
class Button {
  private:
    int pin;
    int stableState = HIGH;
    int lastReading = HIGH;
    unsigned long lastChange = 0;
    unsigned long debounceTime;

  public:
    // Ham khoi tao
    Button(int buttonPin, unsigned long debounceMs) {
      pin = buttonPin;
      debounceTime = debounceMs;
    }

    // Cau hinh nut nhan
    void begin() {
      pinMode(pin, INPUT_PULLUP);
      stableState = digitalRead(pin);
      lastReading = stableState;
      lastChange = millis();
    }

    // Kiem tra su kien nhan nut
    bool wasPressed() {
      int reading = digitalRead(pin);

      if (reading != lastReading) {
        lastChange = millis();
        lastReading = reading;
      }

      if (millis() - lastChange > debounceTime &&
          reading != stableState) {

        stableState = reading;

        // Phat hien canh xuong (HIGH -> LOW)
        if (stableState == LOW) {
          return true;
        }
      }

      return false;
    }
};

// Tao doi tuong Button
Button btn(BTN_PIN, DEBOUNCE_MS);

bool ledState = false;
unsigned int pressCount = 0;

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  btn.begin();

  Serial.print("LAB 03 - MO RONG 3: CLASS BUTTON\r\n");
}

void loop() {
  // Kiem tra nut nhan da duoc chong doi
  if (btn.wasPressed()) {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);

    pressCount++;

    Serial.printf("Nhan lan %u -> LED %s\r\n",
                  pressCount, ledState ? "BAT" : "TAT");
  }
}
