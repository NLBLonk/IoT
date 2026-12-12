/*
 * LAB 04 - Ngắt ngoài (interrupt) + đếm số, nhấn giữ (long press)
 * BTN1 GPIO4: +1   | BTN2 GPIO5: -1   | BTN3 GPIO6: nhấn giữ 2 s để reset
 * LED GPIO17 nháy đúng bằng giá trị bộ đếm mỗi khi bộ đếm thay đổi.
 */
#include <Arduino.h>

#define LED_PIN 17
#define BTN_UP   4
#define BTN_DOWN 5
#define BTN_RST  6

volatile int counter = 0;
volatile bool changed = false;
volatile unsigned long lastIsrUp = 0, lastIsrDown = 0;
const unsigned long ISR_DEBOUNCE = 150;

void IRAM_ATTR isrUp() {
  unsigned long t = millis();
  if (t - lastIsrUp > ISR_DEBOUNCE) { counter++; changed = true; lastIsrUp = t; }
}
void IRAM_ATTR isrDown() {
  unsigned long t = millis();
  if (t - lastIsrDown > ISR_DEBOUNCE) { if (counter > 0) counter--; changed = true; lastIsrDown = t; }
}

// Nháy LED n lần nhưng không chặn: dùng máy trạng thái nhỏ
int blinksLeft = 0; unsigned long blinkT = 0; bool blinkOn = false;
void startBlink(int n) { blinksLeft = n; blinkT = millis(); blinkOn = false; digitalWrite(LED_PIN, LOW); }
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
  pinMode(BTN_UP, INPUT_PULLUP); pinMode(BTN_DOWN, INPUT_PULLUP); pinMode(BTN_RST, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN_UP), isrUp, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_DOWN), isrDown, FALLING);
  Serial.println("LAB 04 - BTN1:+1  BTN2:-1  BTN3 giu 2s: reset");
}

void loop() {
  if (changed) {
    noInterrupts(); int v = counter; changed = false; interrupts();   // đọc biến dùng chung an toàn
    Serial.printf("Bo dem = %d\n", v);
    startBlink(min(v, 10));
  }
  // Nhấn giữ BTN3 (polling): đo thời gian giữ
  static unsigned long pressStart = 0; static bool held = false;
  if (digitalRead(BTN_RST) == LOW) {
    if (pressStart == 0) pressStart = millis();
    if (!held && millis() - pressStart > 2000) {
      held = true;
      noInterrupts(); counter = 0; interrupts();
      Serial.println("RESET bo dem ve 0 (long press)");
      startBlink(3);
    }
  } else { pressStart = 0; held = false; }
  updateBlink();
}
