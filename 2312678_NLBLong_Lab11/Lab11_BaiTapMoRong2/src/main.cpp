/*
 * LAB 11 - Menu trên LCD1602 với 3 nút + lưu cấu hình bằng Preferences (NVS)
 * BTN1 GPIO4: chuyển mục | BTN2 GPIO5: đổi giá trị | BTN3 GPIO6: lưu vào flash
 * LED GPIO17 hoạt động theo cấu hình: TAT / BAT / NHAY, tốc độ nháy, độ sáng.
 * MO RONG 2: Giu CHANGE >=600ms thi lap lai moi 120ms, khong dung delay().
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

#define LED_PIN 17
#define SDA_PIN 41
#define SCL_PIN 40
const int BTN[3] = {4, 5, 6};

LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences prefs;

struct Config { uint8_t mode; uint16_t blinkMs; uint8_t bright; } cfg;
const char* MODE_NAME[] = {"TAT", "BAT", "NHAY"};
int item = 0;          // 0: che do, 1: toc do, 2: do sang
bool dirty = false;

void loadConfig() {
  prefs.begin("lab11", true);
  cfg.mode = prefs.getUChar("mode", 2);
  cfg.blinkMs = prefs.getUShort("blink", 500);
  cfg.bright = prefs.getUChar("bright", 80);
  prefs.end();
}
void saveConfig() {
  prefs.begin("lab11", false);
  prefs.putUChar("mode", cfg.mode); prefs.putUShort("blink", cfg.blinkMs); prefs.putUChar("bright", cfg.bright);
  prefs.end();
  dirty = false;
}

void draw() {
  char l0[17], l1[17];
  const char* names[] = {"Che do", "Toc do nhay", "Do sang"};
  snprintf(l0, 17, "%c%-14s%c", '>', names[item], dirty ? '*' : ' ');
  if (item == 0) snprintf(l1, 17, " %-15s", MODE_NAME[cfg.mode]);
  else if (item == 1) snprintf(l1, 17, " %4u ms        ", cfg.blinkMs);
  else snprintf(l1, 17, " %3u %%          ", cfg.bright);
  lcd.setCursor(0, 0); lcd.print(l0);
  lcd.setCursor(0, 1); lcd.print(l1);
}

bool pressed(int i) {   // phát hiện cạnh nhấn có chống dội cho 3 nút
  static int last[3] = {HIGH, HIGH, HIGH}; static unsigned long t[3] = {0, 0, 0};
  int r = digitalRead(BTN[i]);
  if (r != last[i] && millis() - t[i] > 40) {
    t[i] = millis(); last[i] = r;
    return r == LOW;
  }
  return false;
}

// Một lần nhấn ngắn = một bước; giữ >= 600 ms thì tăng nhanh mỗi 120 ms.
// Lọc dội phím 40 ms, độc lập với MENU và SAVE.
bool changeEvent() {
  static int rawPrev = HIGH, stable = HIGH;
  static unsigned long rawChangedAt = 0, pressAt = 0, repeatedAt = 0;
  unsigned long now = millis();
  int raw = digitalRead(BTN[1]);

  if (raw != rawPrev) {
    rawPrev = raw;
    rawChangedAt = now;
  }
  if (now - rawChangedAt >= 40 && stable != raw) {
    stable = raw;
    if (stable == LOW) {
      pressAt = now;
      repeatedAt = now;
      return true;
    }
  }
  if (stable == LOW && now - pressAt >= 600 && now - repeatedAt >= 120) {
    repeatedAt = now;
    return true;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) pinMode(BTN[i], INPUT_PULLUP);
  ledcSetup(0, 5000, 8); ledcAttachPin(LED_PIN, 0);
  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init(); lcd.backlight();
  loadConfig();
  Serial.printf("Cau hinh doc tu flash: mode=%s blink=%u bright=%u\n", MODE_NAME[cfg.mode], cfg.blinkMs, cfg.bright);
  draw();
}

void loop() {
  if (pressed(0)) { item = (item + 1) % 3; draw(); }
  if (changeEvent()) {
    if (item == 0) cfg.mode = (cfg.mode + 1) % 3;
    else if (item == 1) cfg.blinkMs = cfg.blinkMs >= 2000 ? 100 : cfg.blinkMs + 100;
    else cfg.bright = cfg.bright >= 100 ? 10 : cfg.bright + 10;
    dirty = true; draw();
  }
  if (pressed(2)) {
    saveConfig(); draw();
    lcd.setCursor(10, 1); lcd.print("DA LUU");
    Serial.println("Da luu cau hinh vao NVS");
  }

  // Thực thi cấu hình
  uint8_t duty = cfg.bright * 255 / 100;
  static unsigned long tb = 0; static bool on = false;
  if (cfg.mode == 0) ledcWrite(0, 0);
  else if (cfg.mode == 1) ledcWrite(0, duty);
  else if (millis() - tb >= cfg.blinkMs) { tb = millis(); on = !on; ledcWrite(0, on ? duty : 0); }
}
