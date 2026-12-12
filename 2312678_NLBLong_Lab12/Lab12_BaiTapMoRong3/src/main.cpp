/*
 * LAB 12 - Bài tập mở rộng 3: Cảnh báo nhấp nháy khi vượt 90%
 * ESP32-S3-DevKitC-1; LCD2004 I2C 0x27: SDA41, SCL40.
 * Giữ mạch gốc: biến trở GPIO1, PAGE GPIO4 nối GND, INPUT_PULLUP.
 * Cảnh báo khi raw*100 > 90*4095, đổi sáng/tắt chữ mỗi 500 ms.
 * Thanh ngang và dữ liệu vẫn cập nhật; PAGE vẫn đổi hai trang.
 * Bài này không kế thừa WiFi hoặc bốn biến trở của câu trước.
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

#define POT_PIN 1
#define BTN_PIN 4
LiquidCrystal_I2C lcd(0x27, 20, 4);
const uint32_t REFRESH_MS = 150;
uint32_t lastSample = 0;
uint32_t samples = 0;
uint8_t page = 0;
int raw = 0, vmin = 4095, vmax = 0;

// Ghi đủ 20 ô, xóa phần đuôi cũ mà không clear toàn màn hình mỗi khung.
void printLine(uint8_t row, const char* text) {
  lcd.setCursor(0, row);
  uint8_t i = 0;
  while (i < 20 && text[i] != '\0') lcd.write(uint8_t(text[i++]));
  while (i++ < 20) lcd.write(uint8_t(' '));
}

bool pagePressed(uint32_t now) {
  static int lastRaw = HIGH, stable = HIGH;
  static uint32_t changedAt = 0;
  const int value = digitalRead(BTN_PIN);
  if (value != lastRaw) { lastRaw = value; changedAt = now; }
  if (value != stable && uint32_t(now - changedAt) >= 50) {
    stable = value;
    return stable == LOW;  // Giữ nút không làm đổi trang liên tục.
  }
  return false;
}

void setupCommon() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(POT_PIN, INPUT);
  analogReadResolution(12);
  Wire.begin(41, 40);
  lcd.init();
  lcd.backlight();
  lcd.clear();
}

void sampleAdc() {
  raw = analogRead(POT_PIN);
  ++samples;
  vmin = min(vmin, raw);
  vmax = max(vmax, raw);
}

void renderSystem(uint32_t now, bool showTitle = true) {
  char buf[48];
  const unsigned long s = now / 1000u;
  if (showTitle) printLine(0, "== HE THONG ==");
  snprintf(buf, sizeof(buf), "Uptime %lu:%02lu:%02lu", s/3600, (s/60)%60, s%60);
  printLine(1, buf);
  snprintf(buf, sizeof(buf), "Heap:%lu B", (unsigned long)ESP.getFreeHeap());
  printLine(2, buf);
  snprintf(buf, sizeof(buf), "CPU%u n:%lu", unsigned(ESP.getCpuFreqMHz()), (unsigned long)samples);
  printLine(3, buf);
}

// Năm ký tự: đầy lần lượt 1..5 cột trong ô 5x8 điểm.
void makeBarChars() {
  for (uint8_t fill = 1; fill <= 5; ++fill) {
    byte glyph[8];
    const byte mask = byte(0x1Fu << (5 - fill)) & 0x1Fu;
    for (uint8_t row = 0; row < 8; ++row) glyph[row] = mask;
    lcd.createChar(fill - 1, glyph);
  }
}

void drawBar(int adc) {
  const uint8_t pixels = (uint32_t(adc) * 80u + 2047u) / 4095u;
  lcd.setCursor(4, 2);
  for (uint8_t cell = 0; cell < 16; ++cell) {
    const int fill = constrain(int(pixels) - cell * 5, 0, 5);
    lcd.write(fill == 0 ? uint8_t(' ') : uint8_t(fill - 1));
  }
}

void renderAdc(bool showTitle = true) {
  char buf[48];
  if (showTitle) printLine(0, "== ADC DASHBOARD ==");
  // Điện áp là giá trị quy đổi lý tưởng, không phải phép đo đã hiệu chuẩn.
  snprintf(buf, sizeof(buf), "ADC:%4d V:%.2fV", raw, raw * 3.3 / 4095.0);
  printLine(1, buf);
  snprintf(buf, sizeof(buf), "%3u%%", unsigned(uint32_t(raw) * 100u / 4095u));
  lcd.setCursor(0, 2);
  lcd.print(buf);  // Chỉ ghi 4 ô phần trăm, không xóa thanh bar trước khi vẽ.
  drawBar(raw);
  snprintf(buf, sizeof(buf), "min:%4d max:%4d", vmin, vmax);
  printLine(3, buf);
}

const uint32_t BLINK_MS = 500;
bool alarmActive = false, alarmVisible = false;
uint32_t lastBlink = 0;

bool overThreshold(int adc) {
  // So sánh giá trị chưa làm tròn: raw >= 3686 tương ứng vượt 90%.
  return uint32_t(adc) * 100u > 90u * 4095u;
}

void updateAlarm(uint32_t now) {
  const bool active = overThreshold(raw);
  if (active != alarmActive) {
    alarmActive = active;
    alarmVisible = active;
    lastBlink = now;
    Serial.printf("Canh bao: %s | ADC:%d\r\n", active ? "VUOT 90%" : "BINH THUONG", raw);
  }
}

void setup() {
  setupCommon();
  makeBarChars();
  Serial.println("LAB 12 - Mo rong 3: Canh bao nhap nhay khi ADC vuot 90%");
}

void loop() {
  const uint32_t now = millis();
  bool redraw = false;
  if (pagePressed(now)) { page = (page + 1) % 2; redraw = true; }
  if (samples == 0 || uint32_t(now - lastSample) >= REFRESH_MS) {
    lastSample = now;
    sampleAdc();
    updateAlarm(now);
    redraw = true;
  }
  if (alarmActive && uint32_t(now - lastBlink) >= BLINK_MS) {
    lastBlink = now;
    alarmVisible = !alarmVisible;
    redraw = true;
  }
  if (!redraw) return;
  if (page == 0) renderAdc(!alarmActive);
  else renderSystem(now, !alarmActive);
  // Cảnh báo ở dòng đầu trên cả hai trang; dữ liệu bên dưới vẫn cập nhật.
  if (alarmActive) printLine(0, alarmVisible ? "!! CANH BAO >90% !!" : "");
}
