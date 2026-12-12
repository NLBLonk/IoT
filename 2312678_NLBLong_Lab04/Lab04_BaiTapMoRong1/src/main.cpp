
/*
 * LAB 04 - BAI TAP MO RONG 1: LUU BO DEM BANG PREFERENCES
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 *
 * BTN1 GPIO4: +1 | BTN2 GPIO5: -1.
 * BTN3 GPIO6: giu hon 2 s de reset bo dem ve 0.
 * LED GPIO17: nhay theo gia tri bo dem (toi da 10 lan).
 *
 * Moi nut noi GPIO tuong ung va GND (INPUT_PULLUP).
 * LED qua dien tro 220 ohm, chan am noi GND.
 *
 * Luu bo dem vao Preferences (NVS) khi gia tri thay doi.
 * Khi ESP32 khoi dong lai, doc gia tri da luu.
 * Nhan giu BTN3: reset bo dem ve 0 va luu lai.
 *
 * Su dung attachInterrupt(), volatile va millis().
 * Khong ghi Preferences trong ISR, khong dung delay().
 * Gui R qua Serial de thu khoi dong lai ESP32.
 * Serial dung \r\n de hien thi ket qua.
 */

#include <Arduino.h>
#include <Preferences.h>

#define LED_PIN 17
#define BTN_UP   4
#define BTN_DOWN 5
#define BTN_RST  6

Preferences preferences;

volatile int counter = 0;
volatile bool changed = false;
volatile unsigned long lastIsrUp = 0, lastIsrDown = 0;

const unsigned long ISR_DEBOUNCE = 150;

int lastSaved = 0;
bool storageReady = false;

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

// Luu gia tri bo dem vao NVS
void saveCounter(int value) {
  if (!storageReady || value == lastSaved) return;

  if (preferences.putInt("counter", value) == 4) {
    lastSaved = value;
    Serial.printf("Da luu bo dem = %d\r\n", value);
  } else {
    Serial.print("Loi luu Preferences\r\n");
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

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_RST, INPUT_PULLUP);

  digitalWrite(LED_PIN, LOW);

  // Mo Preferences va doc bo dem da luu
  storageReady = preferences.begin("lab04", false);

  if (storageReady) {
    lastSaved = preferences.getInt("counter", 0);
    counter = lastSaved;
  } else {
    Serial.print("Loi mo Preferences\r\n");
  }

  attachInterrupt(digitalPinToInterrupt(BTN_UP),
                  isrUp, FALLING);

  attachInterrupt(digitalPinToInterrupt(BTN_DOWN),
                  isrDown, FALLING);

  Serial.print("\r\nLAB 04 - MO RONG 1: PREFERENCES\r\n");
  Serial.printf("Bo dem khoi phuc = %d\r\n", counter);
}

void loop() {
  // Doc bo dem an toan va luu khi thay doi
  if (changed) {
    noInterrupts();
    int v = counter;
    changed = false;
    interrupts();

    Serial.printf("Bo dem = %d\r\n", v);

    saveCounter(v);
    startBlink(min(v, 10));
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

      saveCounter(0);
      startBlink(3);
    }
  } else {
    pressStart = 0;
    held = false;
  }

  // Gui R tren Serial de thu khoi dong lai
  if (Serial.available()) {
    char cmd = Serial.read();

    if (cmd == 'R' || cmd == 'r') {
      Serial.print("Dang khoi dong lai ESP32...\r\n");
      Serial.flush();
      ESP.restart();
    }
  }

  updateBlink();
}
