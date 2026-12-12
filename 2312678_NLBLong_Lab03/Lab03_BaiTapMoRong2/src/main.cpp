/*
 * LAB 03 - BAI TAP MO RONG 2: NHAN DUP DE LED NHAY NHANH
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LED do: GPIO17; nut BTN1: GPIO4 (INPUT_PULLUP).
 * LED qua dien tro 220 ohm, chan am noi GND.
 * Nut noi GPIO4 va GND.
 *
 * Nhan 1 lan: dao trang thai LED BAT/TAT.
 * Nhan 2 lan trong 400 ms: LED nhay nhanh 5 lan.
 * Moi lan nhay: BAT 100 ms, TAT 100 ms.
 * Sau khi nhay, LED tro ve trang thai truoc do.
 * Chong doi nut 40 ms bang millis().
 * Khong dung delay().
 * Serial dung \r\n de hien thi ket qua.
 */

#include <Arduino.h>

#define LED_PIN 17
#define BTN_PIN 4

const unsigned long DEBOUNCE_MS = 40;
const unsigned long DOUBLE_CLICK_MS = 400;
const unsigned long BLINK_MS = 100;
const int BLINK_COUNT = 5;

bool ledState = false;
int stableState = HIGH;
int lastReading = HIGH;
unsigned long lastChange = 0;

bool waitingSecond = false;
unsigned long firstClickTime = 0;
unsigned int pressCount = 0;

bool blinking = false;
unsigned long blinkStart = 0;
int blinkStep = 0;

// Bat dau nhap nhay LED
void startBlink() {
  blinking = true;
  blinkStart = millis();
  blinkStep = 0;

  digitalWrite(LED_PIN, HIGH);
  Serial.print("==> LED NHAY NHANH 5 LAN\r\n");
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  digitalWrite(LED_PIN, LOW);

  Serial.print("LAB 03 - MO RONG 2: NHAN DUP\r\n");
}

void loop() {
  unsigned long now = millis();
  int reading = digitalRead(BTN_PIN);

  // Phat hien thay doi tin hieu nut
  if (reading != lastReading) {
    lastChange = now;
    lastReading = reading;
  }

  // Chong doi nut 40 ms
  if (now - lastChange > DEBOUNCE_MS &&
      reading != stableState) {

    stableState = reading;

    if (stableState == LOW && !blinking) {
      pressCount++;

      if (waitingSecond &&
          now - firstClickTime <= DOUBLE_CLICK_MS) {

        // Nhan dup trong 400 ms
        waitingSecond = false;

        Serial.printf("Nhan lan %u -> NHAN DUP\r\n",
                      pressCount);

        startBlink();

      } else {
        // Ghi nhan lan nhan dau tien
        if (waitingSecond) {
          ledState = !ledState;
          digitalWrite(LED_PIN, ledState);
        }

        waitingSecond = true;
        firstClickTime = now;
      }
    }
  }

  // Xu ly nhan don sau 400 ms
  if (waitingSecond &&
      now - firstClickTime > DOUBLE_CLICK_MS) {

    waitingSecond = false;
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);

    Serial.printf("Nhan lan %u -> LED %s\r\n",
                  pressCount,
                  ledState ? "BAT" : "TAT");
  }

  // Dieu khien LED nhay nhanh khong dung delay()
  if (blinking && now - blinkStart >= BLINK_MS) {
    blinkStart += BLINK_MS;
    blinkStep++;

    if (blinkStep >= BLINK_COUNT * 2) {
      blinking = false;

      digitalWrite(LED_PIN, ledState);
      Serial.print("==> KET THUC NHAY NHANH\r\n");

    } else {
      digitalWrite(LED_PIN,
                   blinkStep % 2 == 0 ? HIGH : LOW);
    }
  }
}
