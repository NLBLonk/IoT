/*
 * LAB 02 - Đèn giao thông bằng máy trạng thái (state machine)
 * LED đỏ 17, vàng 16, xanh 15. Không dùng delay().
 */
#include <Arduino.h>

#define LED_RED    17
#define LED_YELLOW 16
#define LED_GREEN  15

enum Light { RED, GREEN, YELLOW };
const unsigned long DURATION[] = { 5000, 4000, 2000 };   // ms cho RED, GREEN, YELLOW
const char* NAME[] = { "DO", "XANH", "VANG" };

Light state = RED;
unsigned long stateStart = 0;
int lastSecShown = -1;

void apply(Light s) {
  digitalWrite(LED_RED,    s == RED);
  digitalWrite(LED_GREEN,  s == GREEN);
  digitalWrite(LED_YELLOW, s == YELLOW);
  Serial.printf("\n==> Den %s (%lu s)\n", NAME[s], DURATION[s] / 1000);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_RED, OUTPUT); pinMode(LED_YELLOW, OUTPUT); pinMode(LED_GREEN, OUTPUT);
  stateStart = millis();
  apply(state);
}

void loop() {
  unsigned long elapsed = millis() - stateStart;
  if (elapsed >= DURATION[state]) {
    state = (state == RED) ? GREEN : (state == GREEN) ? YELLOW : RED;
    stateStart = millis();
    lastSecShown = -1;
    apply(state);
    return;
  }
  int remain = (DURATION[state] - elapsed + 999) / 1000;   // đếm ngược theo giây
  if (remain != lastSecShown) {
    lastSecShown = remain;
    Serial.printf("  con %d s\n", remain);
  }
}
