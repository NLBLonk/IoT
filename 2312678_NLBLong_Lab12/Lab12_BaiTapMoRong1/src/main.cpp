/*
 * LAB 12 - Bài tập mở rộng 1: Thêm trang WiFi RSSI (trang thứ 3)
 * ESP32-S3-DevKitC-1; LCD2004 I2C 0x27: SDA41, SCL40.
 * Biến trở GPIO1; PAGE GPIO4 nối GND, INPUT_PULLUP.
 * Kết nối Wokwi-GUEST không mật khẩu, kênh 6; không chờ bằng delay().
 * PAGE: ADC -> Hệ thống -> WiFi -> ADC; chỉ đọc RSSI khi đã kết nối.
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

void renderAdc() {
  char buf[48];
  printLine(0, "== ADC DASHBOARD ==");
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

#include <WiFi.h>
const uint32_t WIFI_RETRY_MS = 10000;
uint32_t lastWifiAttempt = 0;
int lastWifiStatus = -1;

bool updateWifi(uint32_t now) {
  const int status = WiFi.status();
  const bool changed = status != lastWifiStatus;
  if (changed) {
    lastWifiStatus = status;
    if (status == WL_CONNECTED) {
      Serial.printf("WiFi da ket noi | IP: %s | RSSI: %d dBm\r\n",
                    WiFi.localIP().toString().c_str(), int(WiFi.RSSI()));
    } else {
      Serial.printf("WiFi chua ket noi, status=%d\r\n", status);
    }
  }
  if (status != WL_CONNECTED && uint32_t(now - lastWifiAttempt) >= WIFI_RETRY_MS) {
    lastWifiAttempt = now;
    WiFi.reconnect();  // Thử lại theo lịch, không chờ trong vòng while.
  }
  return changed;
}

void renderWifi() {
  char buf[48];
  printLine(0, "== WIFI 3/3 ==");
  printLine(1, "SSID: Wokwi-GUEST");
  if (WiFi.status() == WL_CONNECTED) {
    snprintf(buf, sizeof(buf), "RSSI: %d dBm", int(WiFi.RSSI()));
    printLine(2, buf);
    snprintf(buf, sizeof(buf), "IP:%s", WiFi.localIP().toString().c_str());
    printLine(3, buf);
  } else {
    printLine(2, "Dang ket noi...");
    printLine(3, "Thu lai moi 10 giay");
  }
}

void setup() {
  setupCommon();
  makeBarChars();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin("Wokwi-GUEST", "", 6);
  lastWifiAttempt = millis();
  Serial.println("LAB 12 - Mo rong 1: PAGE doi ADC / He thong / WiFi");
}

void loop() {
  const uint32_t now = millis();
  bool redraw = updateWifi(now);
  if (pagePressed(now)) { page = (page + 1) % 3; redraw = true; }
  if (samples == 0 || uint32_t(now - lastSample) >= REFRESH_MS) {
    lastSample = now;
    sampleAdc();
    redraw = true;
  }
  if (!redraw) return;
  if (page == 0) renderAdc();
  else if (page == 1) renderSystem(now);
  else renderWifi();
}
