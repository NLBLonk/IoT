
/*
 * LAB 04 - BAI TAP MO RONG 2: DEBOUNCE BANG TIMER PHAN MEM
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 *
 * BTN1 GPIO4: +1 | BTN2 GPIO5: -1.
 * BTN3 GPIO6: giu hon 2 s de reset bo dem ve 0.
 * LED GPIO17: nhay theo bo dem (toi da 10 lan).
 *
 * Moi nut noi GPIO tuong ung va GND (INPUT_PULLUP).
 * LED qua dien tro 220 ohm, chan am noi GND.
 *
 * ISR chi ghi nhan su kien, khong xu ly debounce.
 * Chong doi bang timer phan mem 40 ms trong loop().
 * Nhan giu BTN3 hon 2 s de reset bo dem.
 * Su dung attachInterrupt(), volatile va millis().
 * Khong dung delay().
 * Serial dung \r\n de hien thi ket qua.
 */

#include <Arduino.h>

#define LED_PIN 17
#define BTN_UP   4
#define BTN_DOWN 5
#define BTN_RST  6

const unsigned long DEBOUNCE_MS = 40;

// Co bao su kien tu ngat
volatile bool irqUp = false;
volatile bool irqDown = false;

int counter = 0;
bool changed = false;

// ISR chi ghi nhan su kien
void IRAM_ATTR isrUp() {
  irqUp = true;
}

void IRAM_ATTR isrDown() {
  irqDown = true;
}

// Cau truc quan ly chong doi bang timer
struct DebounceButton {
  int pin;
  bool tracking = false;
  int stableState = HIGH;
  int lastReading = HIGH;
  unsigned long lastChange = 0;

  // Ham khoi tao
  DebounceButton(int buttonPin) {
    pin = buttonPin;
  }
};

DebounceButton btnUp(BTN_UP);
DebounceButton btnDown(BTN_DOWN);

// Kiem tra nut nhan bang millis()
bool updateButton(DebounceButton &btn,
                  bool triggered,
                  unsigned long now) {

  if (triggered) btn.tracking = true;

  if (!btn.tracking) return false;

  int reading = digitalRead(btn.pin);

  // Tin hieu thay doi: bat dau dem lai
  if (reading != btn.lastReading) {
    btn.lastReading = reading;
    btn.lastChange = now;
  }

  // Chi chap nhan khi tin hieu on dinh
  if (now - btn.lastChange >= DEBOUNCE_MS) {
    if (reading != btn.stableState) {
      btn.stableState = reading;

      if (btn.stableState == LOW) {
        return true;
      }
    }

    // Nha nut on dinh: cho lan nhan moi
    if (btn.stableState == HIGH && reading == HIGH) {
      btn.tracking = false;
    }
  }

  return false;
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

  Serial.print("LAB 04 - MO RONG 2: TIMER DEBOUNCE\r\n");
}

void loop() {
  unsigned long now = millis();

  // Lay co ngat va xoa co an toan
  noInterrupts();

  bool upEvent = irqUp;
  bool downEvent = irqDown;

  irqUp = false;
  irqDown = false;

  interrupts();

  // Xu ly nut tang bang timer phan mem
  if (updateButton(btnUp, upEvent, now)) {
    counter++;
    changed = true;
  }

  // Xu ly nut giam bang timer phan mem
  if (updateButton(btnDown, downEvent, now)) {
    if (counter > 0) counter--;
    changed = true;
  }

  // Hien thi bo dem khi thay doi
  if (changed) {
    changed = false;

    Serial.printf("Bo dem = %d\r\n", counter);
    startBlink(min(counter, 10));
  }

  // Nhan giu BTN3 de reset bo dem
  static unsigned long pressStart = 0;
  static bool held = false;

  if (digitalRead(BTN_RST) == LOW) {
    if (pressStart == 0) pressStart = millis();

    if (!held && millis() - pressStart > 2000) {
      held = true;
      counter = 0;
      changed = false;

      Serial.print("RESET bo dem ve 0 (long press)\r\n");
      startBlink(3);
    }
  } else {
    pressStart = 0;
    held = false;
  }

  updateBlink();
}
