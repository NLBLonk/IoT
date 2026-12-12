
/*
 * LAB 04 - BAI TAP MO RONG 3: AUTO-REPEAT KHI NHAN GIU +1
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 *
 * BTN1 GPIO4: nhan +1, giu de tu dong tang nhanh.
 * BTN2 GPIO5: -1, bo dem khong nho hon 0.
 * BTN3 GPIO6: giu hon 2 s de reset ve 0.
 * LED GPIO17: nhay theo bo dem (toi da 10 lan).
 *
 * Moi nut noi GPIO tuong ung va GND (INPUT_PULLUP).
 * LED qua dien tro 220 ohm, chan am noi GND.
 *
 * Nhan +1 mot lan: bo dem tang 1.
 * Giu +1 tu 700 ms: moi 150 ms tu dong tang 1.
 * Tha nut +1: dung che do auto-repeat.
 * LED nhay theo gia tri cuoi sau khi tha nut.
 *
 * ISR chong doi 150 ms nhu bai goc.
 * Su dung attachInterrupt(), volatile va millis().
 * Khong dung delay().
 * Serial dung \r\n de hien thi ket qua.
 */

#include <Arduino.h>

#define LED_PIN  17
#define BTN_UP   4
#define BTN_DOWN 5
#define BTN_RST  6

volatile int counter = 0;
volatile bool changed = false;
volatile unsigned long lastIsrUp = 0, lastIsrDown = 0;

const unsigned long ISR_DEBOUNCE = 150;
const unsigned long HOLD_MS = 700;
const unsigned long REPEAT_MS = 150;

// Ngat nut tang
void IRAM_ATTR isrUp() {
  unsigned long t = millis();

  if (t - lastIsrUp > ISR_DEBOUNCE) {
    counter++;
    changed = true;
    lastIsrUp = t;
  }
}

// Ngat nut giam
void IRAM_ATTR isrDown() {
  unsigned long t = millis();

  if (t - lastIsrDown > ISR_DEBOUNCE) {
    if (counter > 0) counter--;
    changed = true;
    lastIsrDown = t;
  }
}

// Nhay LED khong dung delay()
int blinksLeft = 0;
unsigned long blinkT = 0;
bool blinkOn = false;

void startBlink(int n) {
  blinksLeft = n;
  blinkT = millis();
  blinkOn = false;
  digitalWrite(LED_PIN, LOW);
}

void updateBlink() {
  if (blinksLeft <= 0) return;

  if (millis() - blinkT >= 200) {
    blinkT = millis();
    blinkOn = !blinkOn;

    digitalWrite(LED_PIN, blinkOn);

    if (!blinkOn) blinksLeft--;
  }
}

// Quan ly che do nhan giu +1
bool upWasPressed = false;
bool autoRepeating = false;

unsigned long holdStart = 0;
unsigned long lastRepeat = 0;

void updateAutoRepeat() {
  unsigned long now = millis();
  bool pressed = (digitalRead(BTN_UP) == LOW);

  if (pressed) {
    // Bat dau nhan giu
    if (!upWasPressed) {
      upWasPressed = true;
      holdStart = now;
      lastRepeat = now;
    }

    // Giu qua 700 ms thi tu dong tang
    if (now - holdStart >= HOLD_MS &&
        now - lastRepeat >= REPEAT_MS) {

      lastRepeat = now;

      if (!autoRepeating) {
        autoRepeating = true;
        Serial.print("==> BAT DAU AUTO-REPEAT\r\n");
      }

      noInterrupts();
      counter++;
      changed = true;
      interrupts();
    }

  } else {
    // Tha nut thi dung tang tu dong
    if (upWasPressed) {
      upWasPressed = false;

      if (autoRepeating) {
        autoRepeating = false;

        noInterrupts();
        int v = counter;
        interrupts();

        Serial.print("==> KET THUC AUTO-REPEAT\r\n");
        startBlink(min(v, 10));
      }
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_RST, INPUT_PULLUP);

  digitalWrite(LED_PIN, LOW);

  attachInterrupt(digitalPinToInterrupt(BTN_UP),
                  isrUp, FALLING);

  attachInterrupt(digitalPinToInterrupt(BTN_DOWN),
                  isrDown, FALLING);

  Serial.print("LAB 04 - MO RONG 3: AUTO-REPEAT\r\n");
}

void loop() {
  // Xu ly nhan giu nut +1
  updateAutoRepeat();

  // Cap nhat bo dem khi thay doi
  if (changed) {
    noInterrupts();
    int v = counter;
    changed = false;
    interrupts();

    Serial.printf("Bo dem = %d\r\n", v);

    // Khong khoi dong lai nhay LED lien tuc
    // khi dang auto-repeat
    if (!autoRepeating) {
      startBlink(min(v, 10));
    }
  }

  // Nhan giu BTN3 de reset bo dem
  static unsigned long pressStart = 0;
  static bool held = false;

  if (digitalRead(BTN_RST) == LOW) {
    if (pressStart == 0) pressStart = millis();

    if (!held && millis() - pressStart > 2000) {
      held = true;

      noInterrupts();
      counter = 0;
      changed = false;
      interrupts();

      Serial.print("RESET bo dem ve 0 (long press)\r\n");
      startBlink(3);
    }
  } else {
    pressStart = 0;
    held = false;
  }

  updateBlink();
}
