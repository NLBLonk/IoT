/*
 * LAB 11 - Menu trên LCD1602 với 3 nút + lưu cấu hình bằng Preferences (NVS)
 * BTN1 GPIO4: chuyển mục | BTN2 GPIO5: đổi giá trị | BTN3 GPIO6: lưu vào flash
 * LED GPIO17 hoạt động theo cấu hình: TAT / BAT / NHAY, tốc độ nháy, độ sáng.
 * MO RONG 1: Muc thu tu MENU "Khoi phuc goc", nhan CHANGE de xoa NVS bang prefs.clear().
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
int item = 0;          // 0: che do, 1: toc do, 2: do sang, 3: khoi phuc mac dinh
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

// Xoa cau hinh luu trong NVS va khoi phuc gia tri goc.
// Sau khi reset board, loadConfig() se doc cac gia tri mac dinh.
bool restoreDefaults() {
  if (!prefs.begin("lab11", false)) {
    Serial.print("Khong mo duoc NVS\r\n");
    return false;
  }
  bool cleared = prefs.clear();
  prefs.end();
  if (!cleared) {
    Serial.print("Xoa NVS that bai\r\n");
    return false;
  }
  cfg.mode = 2;       // NHAY
  cfg.blinkMs = 500;  // 500 ms
  cfg.bright = 80;    // 80%
  dirty = false;
  Serial.print("Da khoi phuc mac dinh va xoa NVS\r\n");
  return true;
}

void draw() {
  char l0[17], l1[17];
  const char* names[] = {"Che do", "Toc do nhay", "Do sang", "Khoi phuc goc"};
  snprintf(l0, 17, "%c%-14s%c", '>', names[item], dirty ? '*' : ' ');
  if (item == 0) snprintf(l1, 17, " %-15s", MODE_NAME[cfg.mode]);
  else if (item == 1) snprintf(l1, 17, " %4u ms        ", cfg.blinkMs);
  else if (item == 2) snprintf(l1, 17, " %3u %%          ", cfg.bright);
  else snprintf(l1, 17, " %-15s", "Nhan CHANGE");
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
  if (pressed(0)) { item = (item + 1) % 4; draw(); }
  if (pressed(1)) {
    if (item == 3) {
      if (restoreDefaults()) {
        draw();
        lcd.setCursor(1, 1); lcd.print("DA KHOI PHUC");
      }
    } else {
      if (item == 0) cfg.mode = (cfg.mode + 1) % 3;
      else if (item == 1) cfg.blinkMs = cfg.blinkMs >= 2000 ? 100 : cfg.blinkMs + 100;
      else cfg.bright = cfg.bright >= 100 ? 10 : cfg.bright + 10;
      dirty = true; draw();
    }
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
