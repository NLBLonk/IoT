/*
 * LAB 18 - Màn hình TFT ILI9341 (SPI) 240x320: dashboard đồng hồ đo
 * SPI mặc định ESP32-S3: MOSI 11, SCK 12, MISO 13; CS 10, DC 9, RST 8.
 * Biến trở GPIO1 -> kim đồng hồ + thanh bar + đồ thị.
 */
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

#define TFT_CS  10
#define TFT_DC  9
#define TFT_RST 8
#define POT_PIN 1
Adafruit_ILI9341 tft(TFT_CS, TFT_DC, TFT_RST);

const int CX = 120, CY = 130, R = 90;
float lastAngle = -1;

void drawDialFace() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_CYAN); tft.setTextSize(2);
  tft.setCursor(30, 8); tft.print("ESP32-S3 DASHBOARD");
  for (int i = 0; i <= 10; i++) {          // vạch chia 0..100 trên cung 180 độ
    float a = PI + i * PI / 10;
    int x1 = CX + cos(a) * (R - 10), y1 = CY + sin(a) * (R - 10);
    int x2 = CX + cos(a) * R, y2 = CY + sin(a) * R;
    tft.drawLine(x1, y1, x2, y2, ILI9341_WHITE);
  }
  tft.drawCircle(CX, CY, R + 2, ILI9341_DARKGREY);
  tft.fillCircle(CX, CY, 6, ILI9341_RED);
  tft.drawRect(10, 250, 220, 20, ILI9341_WHITE);
}

void drawNeedle(float angle, uint16_t color) {
  int x = CX + cos(angle) * (R - 16), y = CY + sin(angle) * (R - 16);
  tft.drawLine(CX, CY, x, y, color);
  tft.drawLine(CX + 1, CY, x + 1, y, color);
}

void setup() {
  Serial.begin(115200);
  tft.begin();
  tft.setRotation(0);
  drawDialFace();
}

void loop() {
  static unsigned long t = 0;
  if (millis() - t < 100) return;
  t = millis();
  int raw = analogRead(POT_PIN);
  float pct = raw * 100.0 / 4095;
  float angle = PI + pct / 100.0 * PI;
  if (fabs(angle - lastAngle) > 0.01) {
    if (lastAngle >= 0) drawNeedle(lastAngle, ILI9341_BLACK);   // xoá kim cũ (vẽ đè màu nền)
    drawNeedle(angle, ILI9341_YELLOW);
    tft.fillCircle(CX, CY, 6, ILI9341_RED);
    lastAngle = angle;
  }
  tft.setTextColor(ILI9341_WHITE, ILI9341_BLACK); tft.setTextSize(3);
  tft.setCursor(70, 160); tft.printf("%5.1f%%", pct);
  tft.setTextSize(2); tft.setCursor(20, 200); tft.printf("ADC %4d  %.2fV ", raw, raw * 3.3 / 4095);
  int w = pct / 100 * 216;
  uint16_t col = pct < 60 ? ILI9341_GREEN : pct < 85 ? ILI9341_ORANGE : ILI9341_RED;
  tft.fillRect(12, 252, w, 16, col);
  tft.fillRect(12 + w, 252, 216 - w, 16, ILI9341_BLACK);
  tft.setCursor(20, 290); tft.printf("Uptime %lus ", millis() / 1000);
}
