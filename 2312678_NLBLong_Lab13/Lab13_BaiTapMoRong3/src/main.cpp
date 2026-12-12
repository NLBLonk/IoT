/*
 * LAB 13 - OLED SSD1306 128x64: chữ nhiều cỡ, hình học, bitmap, đảo màu
 * Mo rong 3: do FPS khi bong nay (tinh theo so frame va thoi gian thuc).
 * OLED I2C 0x3C: SDA GPIO41, SCL GPIO40.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 oled(128, 64, &Wire, -1);

// Bitmap 16x16 hình ngôi nhà (mỗi hàng 2 byte)
const unsigned char HOUSE[] PROGMEM = {
  0x01,0x80, 0x03,0xC0, 0x07,0xE0, 0x0F,0xF0, 0x1F,0xF8, 0x3F,0xFC, 0x7F,0xFE, 0xFF,0xFF,
  0x30,0x0C, 0x30,0x0C, 0x33,0xCC, 0x33,0xCC, 0x33,0xCC, 0x30,0x0C, 0x3F,0xFC, 0x3F,0xFC };

int page = 0;

void pageText() {
  oled.setTextSize(1); oled.setCursor(0, 0); oled.println("Size 1: DLU - CNTT");
  oled.setTextSize(2); oled.println("Size 2");
  oled.setTextSize(3); oled.println("ESP32");
}
void pageShapes() {
  oled.drawRect(0, 0, 40, 30, SSD1306_WHITE);
  oled.fillRect(45, 0, 40, 30, SSD1306_WHITE);
  oled.drawCircle(108, 15, 14, SSD1306_WHITE);
  oled.drawTriangle(0, 63, 30, 35, 60, 63, SSD1306_WHITE);
  oled.fillRoundRect(70, 38, 55, 24, 6, SSD1306_WHITE);
  oled.setTextColor(SSD1306_BLACK); oled.setCursor(78, 46); oled.print("ROUND"); oled.setTextColor(SSD1306_WHITE);
}
void pageBitmap() {
  for (int i = 0; i < 6; i++) oled.drawBitmap(4 + i * 21, 6, HOUSE, 16, 16, SSD1306_WHITE);
  oled.setTextSize(1); oled.setCursor(10, 34); oled.print("Smart Home Lab");
  oled.drawLine(0, 48, 127, 48, SSD1306_WHITE);
  oled.setCursor(10, 54); oled.printf("Uptime %lus", millis() / 1000);
}
// Mo rong 3: do FPS that bang millis(), gom thoi gian ve va OLED I2C display().
void pageAnim() {
  static float x = 10, y = 10, vx = 2.2, vy = 1.6;
  const int frameTotal = 60;
  unsigned long animStart = millis();
  unsigned long windowStart = animStart;
  unsigned int framesInWindow = 0;
  float fpsRecent = 0.0f;

  for (int f = 0; f < frameTotal; f++) {
    oled.clearDisplay();
    oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
    x += vx; y += vy;
    if (x < 5 || x > 122) vx = -vx;
    if (y < 5 || y > 58) vy = -vy;
    oled.fillCircle(x, y, 4, SSD1306_WHITE);

    // Dat thong tin FPS tren man hinh, khong anh huong va cham bong.
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(4, 4);
    oled.print("FPS:"); oled.print(fpsRecent, 1);
    oled.display();
    delay(30); // Giu toc do cua project mau de co so sanh.

    framesInWindow++;
    unsigned long now = millis();
    unsigned long elapsed = now - windowStart;
    if (elapsed >= 1000) {
      fpsRecent = framesInWindow * 1000.0f / elapsed;
      Serial.printf("FPS hien tai: %.2f (%u frames / %lu ms)\r\n",
                    fpsRecent, framesInWindow, elapsed);
      windowStart = now;
      framesInWindow = 0;
    }
  }

  unsigned long totalTime = millis() - animStart;
  if (totalTime > 0) {
    float fpsAverage = frameTotal * 1000.0f / totalTime;
    Serial.printf("FPS trung binh: %.2f (%d frames / %lu ms)\r\n",
                  fpsAverage, frameTotal, totalTime);
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(41, 40);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { Serial.println("Khong tim thay OLED!"); while (true) delay(1000); }
  oled.setTextColor(SSD1306_WHITE);
}

void loop() {
  oled.clearDisplay(); oled.invertDisplay(false);
  switch (page) {
    case 0: pageText(); break;
    case 1: pageShapes(); break;
    case 2: pageBitmap(); break;
    case 3: pageAnim(); break;
    case 4: pageText(); oled.invertDisplay(true); break;   // đảo màu phần cứng
  }
  if (page != 3) { oled.display(); delay(2500); }
  page = (page + 1) % 5;
}
