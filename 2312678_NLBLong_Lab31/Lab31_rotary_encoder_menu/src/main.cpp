/*
 * LAB 31 - Rotary encoder KY-040: menu chỉnh thông số trên LCD
 * CLK GPIO4, DT GPIO5, SW GPIO6 | LED PWM GPIO17 | Buzzer GPIO18 | LCD
 * Xoay: chọn mục / đổi giá trị. Nhấn: vào/thoát chế độ chỉnh.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define ENC_CLK 4
#define ENC_DT  5
#define ENC_SW  6
#define LED_PIN 17
#define BUZZER  18
LiquidCrystal_I2C lcd(0x27, 16, 2);

volatile int encDelta = 0;
void IRAM_ATTR onClk() {                 // CLK xuống: DT=HIGH -> chiều kim đồng hồ
  if (digitalRead(ENC_DT) == HIGH) encDelta++; else encDelta--;
}

struct Item { const char* name; int value, minV, maxV, step; };
Item items[] = { {"Do sang LED %", 50, 0, 100, 5}, {"Tan so coi Hz", 1000, 200, 4000, 100}, {"Bip (0/1)", 0, 0, 1, 1} };
const int N = 3;
int sel = 0; bool editing = false;

void draw() {
  lcd.setCursor(0, 0); lcd.printf("%c%-15s", editing ? '*' : '>', items[sel].name);
  lcd.setCursor(0, 1); lcd.printf("  %-6d  [%d/%d]  ", items[sel].value, sel + 1, N);
}

void apply() {
  ledcWrite(0, items[0].value * 255 / 100);
  if (items[2].value) tone(BUZZER, items[1].value); else noTone(BUZZER);
}

void setup() {
  Serial.begin(115200);
  pinMode(ENC_CLK, INPUT_PULLUP); pinMode(ENC_DT, INPUT_PULLUP); pinMode(ENC_SW, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_CLK), onClk, FALLING);
  ledcSetup(0, 5000, 8); ledcAttachPin(LED_PIN, 0);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  draw(); apply();
}

void loop() {
  noInterrupts(); int d = encDelta; encDelta = 0; interrupts();
  if (d) {
    if (editing) {
      Item& it = items[sel];
      it.value = constrain(it.value + d * it.step, it.minV, it.maxV);
      apply();
      Serial.printf("%s = %d\n", it.name, it.value);
    } else sel = ((sel + d) % N + N) % N;
    draw();
  }
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(ENC_SW);
  if (b != last && millis() - tb > 50) { tb = millis(); last = b; if (b == LOW) { editing = !editing; draw(); } }
}
