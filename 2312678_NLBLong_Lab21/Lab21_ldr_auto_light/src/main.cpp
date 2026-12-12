/*
 * LAB 21 - Cảm biến ánh sáng LDR: đo lux, tự động điều chỉnh đèn
 * LDR AO GPIO2 | LED (đèn đường) PWM GPIO17 | LCD1602 | Nút GPIO4: AUTO/MANUAL ON/OFF
 * Công thức lux theo tài liệu Wokwi (GAMMA 0.7, RL10 50kΩ), quy đổi cho ADC 12 bit, 3.3 V.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

#define LDR_PIN 2
#define LED_PIN 17
#define BTN_PIN 4
const float GAMMA = 0.7, RL10 = 50;

LiquidCrystal_I2C lcd(0x27, 16, 2);
int mode = 0;   // 0 AUTO, 1 luôn bật, 2 luôn tắt
const char* MODE_NAME[] = {"AUTO", "ON  ", "OFF "};

float readLux() {
  int a = analogRead(LDR_PIN);
  float v = a / 4095.0 * 3.3;
  if (v >= 3.29) v = 3.29;
  float r = 2000 * v / (1 - v / 3.3);
  return pow(RL10 * 1e3 * pow(10, GAMMA) / r, 1 / GAMMA);
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  ledcSetup(0, 5000, 8); ledcAttachPin(LED_PIN, 0);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
}

void loop() {
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) { tb = millis(); last = b; if (b == LOW) mode = (mode + 1) % 3; }

  static unsigned long t = 0;
  if (millis() - t < 300) return;
  t = millis();
  float lux = readLux();
  int duty;
  if (mode == 1) duty = 255;
  else if (mode == 2) duty = 0;
  else {
    // Trời càng tối đèn càng sáng: <10 lux sáng 100%, >500 lux tắt, ở giữa theo thang log
    if (lux <= 10) duty = 255;
    else if (lux >= 500) duty = 0;
    else duty = 255 * (1 - (log10(lux) - 1) / (log10(500) - 1));
  }
  ledcWrite(0, duty);
  lcd.setCursor(0, 0); lcd.printf("Lux:%-8.1f%s", lux, MODE_NAME[mode]);
  lcd.setCursor(0, 1); lcd.printf("Den: %3d%%       ", duty * 100 / 255);
  Serial.printf("lux=%.1f duty=%d mode=%s\n", lux, duty, MODE_NAME[mode]);
}
