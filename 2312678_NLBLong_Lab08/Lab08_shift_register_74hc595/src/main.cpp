/*
 * LAB 08 - Mở rộng ngõ ra bằng thanh ghi dịch 74HC595
 * 74HC595: DS=GPIO11, SHCP=GPIO12, STCP=GPIO10 -> Q0..Q7 nối LED bar graph.
 * Nút GPIO4 đổi hiệu ứng: Knight Rider / đếm nhị phân / làm đầy / nhấp nháy.
 */
#include <Arduino.h>

#define DATA_PIN  11
#define CLOCK_PIN 12
#define LATCH_PIN 10
#define BTN_PIN   4

int effect = 0;
const char* EFFECT_NAME[] = {"Knight Rider", "Dem nhi phan", "Lam day", "Nhap nhay"};

void write595(uint8_t v) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, v);   // dịch 8 bit
  digitalWrite(LATCH_PIN, HIGH);                // chốt ra Q0..Q7
}

void setup() {
  Serial.begin(115200);
  pinMode(DATA_PIN, OUTPUT); pinMode(CLOCK_PIN, OUTPUT); pinMode(LATCH_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  write595(0);
  Serial.printf("LAB 08 - Hieu ung: %s\n", EFFECT_NAME[effect]);
}

void loop() {
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) {
    tb = millis(); last = b;
    if (b == LOW) { effect = (effect + 1) % 4; Serial.printf("Hieu ung: %s\n", EFFECT_NAME[effect]); }
  }

  static unsigned long t = 0; static int step = 0;
  if (millis() - t < 120) return;
  t = millis(); step++;

  uint8_t v = 0;
  switch (effect) {
    case 0: { int p = step % 14; int pos = p < 8 ? p : 14 - p; v = 1 << pos; break; }
    case 1: v = step & 0xFF; break;
    case 2: { int n = step % 9; v = (n == 0) ? 0 : (0xFF >> (8 - n)); break; }
    case 3: v = (step % 2) ? 0xAA : 0x55; break;
  }
  write595(v);
}
