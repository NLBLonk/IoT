/*
 * LAB 20 - Cảm biến nhiệt NTC (analog) -> OLED: giá trị, min/max, thanh nhiệt kế
 * NTC OUT GPIO2 (ADC1). OLED I2C SDA41/SCL40. Nút GPIO4 reset min/max.
 * Công thức Beta (β = 3950, R0 = 10k tại 25 °C) theo tài liệu Wokwi.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#define NTC_PIN 2
#define BTN_PIN 4
const float BETA = 3950;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
float tMin = 1e9, tMax = -1e9;

float readCelsius() {
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(NTC_PIN);   // trung bình 16 mẫu chống nhiễu
  float a = sum / 16.0;
  if (a < 1) a = 1; if (a > 4094) a = 4094;
  return 1 / (log(1 / (4095.0 / a - 1)) / BETA + 1.0 / 298.15) - 273.15;
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  Wire.begin(41, 40);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.setTextColor(SSD1306_WHITE);
}

void loop() {
  if (digitalRead(BTN_PIN) == LOW) { tMin = 1e9; tMax = -1e9; }
  static unsigned long t = 0;
  if (millis() - t < 500) return;
  t = millis();
  float c = readCelsius();
  tMin = min(tMin, c); tMax = max(tMax, c);
  Serial.printf("temp:%.2f\n", c);

  oled.clearDisplay();
  oled.setTextSize(1); oled.setCursor(0, 0); oled.print("NTC Thermistor");
  oled.setTextSize(3); oled.setCursor(0, 18); oled.printf("%.1f", c);
  oled.setTextSize(1); oled.print(" o"); oled.setTextSize(2); oled.print("C");
  oled.setTextSize(1); oled.setCursor(0, 54); oled.printf("min %.1f  max %.1f", tMin, tMax);
  // nhiệt kế -24..80 °C
  int h = constrain(map((int)c, -24, 80, 0, 44), 0, 44);
  oled.drawRoundRect(114, 8, 10, 46, 4, SSD1306_WHITE);
  oled.fillRect(116, 52 - h, 6, h, SSD1306_WHITE);
  oled.display();
}
