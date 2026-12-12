/*
 * LAB 12 - Bài tập mở rộng 2: Thanh bar dọc 8 mức cho 4 kênh độc lập
 * ESP32-S3-DevKitC-1; LCD2004 I2C 0x27: SDA41, SCL40; PAGE GPIO4.
 * Giữ biến trở CH1 GPIO1; thêm CH2 GPIO2, CH3 GPIO5, CH4 GPIO6.
 * Mỗi bar cao 2 ô, rộng 3 ô; 8 mức sáng và mức 0 tắt hoàn toàn.
 * PAGE: 4 bar dọc <-> Hệ thống. Bài này không kế thừa trang WiFi.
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

void renderSystem(uint32_t now) {
  char buf[48];
  const unsigned long s = now / 1000u;
  printLine(0, "== HE THONG ==");
  snprintf(buf, sizeof(buf), "Uptime %lu:%02lu:%02lu", s/3600, (s/60)%60, s%60);
  printLine(1, buf);
  snprintf(buf, sizeof(buf), "Heap:%lu B", (unsigned long)ESP.getFreeHeap());
  printLine(2, buf);
  snprintf(buf, sizeof(buf), "CPU%u n:%lu", unsigned(ESP.getCpuFreqMHz()), (unsigned long)samples);
  printLine(3, buf);
}

const uint8_t POT_PINS[4] = {1, 2, 5, 6};
uint16_t channelRaw[4] = {0, 0, 0, 0};

// Một bar cao 2 ô = 16 hàng điểm. Mỗi mức tăng 2 hàng: 8 mức sáng.
// Chỉ cần 4 ký tự (2,4,6,8 hàng đầy), không vượt 8 vị trí CGRAM.
void makeVerticalChars() {
  for (uint8_t level = 1; level <= 4; ++level) {
    byte glyph[8];
    for (uint8_t row = 0; row < 8; ++row)
      glyph[row] = row >= 8 - 2 * level ? 0x1F : 0;
    lcd.createChar(level - 1, glyph);
  }
}

uint8_t verticalLevel(uint16_t adc) {
  return (uint32_t(adc) * 8u + 2047u) / 4095u; // Làm tròn về mức 0..8.
}

void drawVerticalBar(uint8_t col, uint8_t level) {
  const uint8_t bottom = level < 4 ? level : 4;
  const uint8_t top = level > 4 ? level - 4 : 0;
  // Mỗi kênh chiếm 5 cột: khoảng trống + bar rộng 3 ô + khoảng trống.
  for (uint8_t row = 1; row <= 2; ++row) {
    const uint8_t fill = row == 1 ? top : bottom;
    lcd.setCursor(col, row);
    lcd.write(uint8_t(' '));
    for (uint8_t i = 0; i < 3; ++i)
      lcd.write(fill == 0 ? uint8_t(' ') : uint8_t(fill - 1));
    lcd.write(uint8_t(' '));
  }
}

void renderChannels() {
  printLine(0, "CH1  CH2  CH3  CH4");
  for (uint8_t channel = 0; channel < 4; ++channel) {
    drawVerticalBar(channel * 5, verticalLevel(channelRaw[channel]));
    char buf[6];
    const uint8_t percent = uint32_t(channelRaw[channel]) * 100u / 4095u;
    snprintf(buf, sizeof(buf), "%3u%% ", unsigned(percent));
    lcd.setCursor(channel * 5, 3);
    lcd.print(buf);
  }
}

void setup() {
  setupCommon();
  for (uint8_t pin : POT_PINS) pinMode(pin, INPUT);
  makeVerticalChars();
  Serial.println("LAB 12 - Mo rong 2: 4 kenh GPIO1/2/5/6; PAGE xem he thong");
}

void loop() {
  const uint32_t now = millis();
  bool redraw = false;
  if (pagePressed(now)) { page = (page + 1) % 2; redraw = true; }
  if (samples == 0 || uint32_t(now - lastSample) >= REFRESH_MS) {
    lastSample = now;
    for (uint8_t i = 0; i < 4; ++i) channelRaw[i] = analogRead(POT_PINS[i]);
    ++samples;  // Một lượt đọc đủ bốn kênh được tính là một mẫu.
    redraw = true;
  }
  if (!redraw) return;
  if (page == 0) renderChannels();
  else renderSystem(now);
}
