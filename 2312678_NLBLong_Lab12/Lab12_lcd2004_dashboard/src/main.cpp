/*
 * LAB 12 - LCD2004 dashboard: thanh bar bằng ký tự tự tạo, nhiều dòng thông tin
 * LCD2004 I2C 0x27 (SDA 41, SCL 40), biến trở GPIO1, nút GPIO4 = đổi trang.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define POT_PIN 1
#define BTN_PIN 4
LiquidCrystal_I2C lcd(0x27, 20, 4);

// 5 mức đầy của một ô (0..5 cột sáng)
void makeBarChars() {
  for (int lvl = 1; lvl <= 5; lvl++) {
    byte c[8];
    byte row = 0;
    for (int b = 0; b < lvl; b++) row |= (0x10 >> b);
    for (int i = 0; i < 8; i++) c[i] = row;
    lcd.createChar(lvl - 1, c);
  }
}

// Vẽ thanh ngang độ dài `cells` ô, mức 0..1
void drawBar(int col, int row, int cells, float level) {
  int px = level * cells * 5 + 0.5;
  lcd.setCursor(col, row);
  for (int i = 0; i < cells; i++) {
    int fill = constrain(px - i * 5, 0, 5);
    if (fill == 0) lcd.print(' '); else lcd.write(byte(fill - 1));
  }
}

int page = 0;
uint32_t samples = 0; int vmin = 4095, vmax = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  Wire.begin(41, 40);
  lcd.init(); lcd.backlight();
  makeBarChars();
}

void loop() {
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) { tb = millis(); last = b; if (b == LOW) { page = !page; lcd.clear(); } }

  static unsigned long t = 0;
  if (millis() - t < 150) return;
  t = millis();

  int raw = analogRead(POT_PIN); samples++;
  vmin = min(vmin, raw); vmax = max(vmax, raw);
  char buf[21];
  if (page == 0) {
    lcd.setCursor(0, 0); lcd.print("== ADC DASHBOARD == ");
    snprintf(buf, 21, "ADC:%4d  V:%4.2fV   ", raw, raw * 3.3 / 4095); lcd.setCursor(0, 1); lcd.print(buf);
    snprintf(buf, 21, "%3d%%", raw * 100 / 4095); lcd.setCursor(0, 2); lcd.print(buf);
    drawBar(4, 2, 16, raw / 4095.0);
    snprintf(buf, 21, "min:%4d  max:%4d  ", vmin, vmax); lcd.setCursor(0, 3); lcd.print(buf);
  } else {
    unsigned long s = millis() / 1000;
    lcd.setCursor(0, 0); lcd.print("== HE THONG ==      ");
    snprintf(buf, 21, "Uptime: %02lu:%02lu:%02lu   ", s / 3600, (s / 60) % 60, s % 60); lcd.setCursor(0, 1); lcd.print(buf);
    snprintf(buf, 21, "Heap: %6u B     ", ESP.getFreeHeap()); lcd.setCursor(0, 2); lcd.print(buf);
    snprintf(buf, 21, "CPU %3u MHz n=%-6lu", ESP.getCpuFreqMHz(), (unsigned long)samples); lcd.setCursor(0, 3); lcd.print(buf);
  }
}
