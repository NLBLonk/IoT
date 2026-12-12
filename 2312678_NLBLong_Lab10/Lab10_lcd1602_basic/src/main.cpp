/*
 * LAB 10 - LCD1602 I2C: in chữ, ký tự tự tạo, chữ chạy
 * LCD I2C 0x27: SDA GPIO41, SCL GPIO40 (giống hệt project mẫu)
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define SDA_PIN 41
#define SCL_PIN 40
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Ký tự tự tạo 5x8: mỗi byte là 1 hàng, 5 bit thấp là điểm ảnh
byte heart[8]  = {0b00000, 0b01010, 0b11111, 0b11111, 0b11111, 0b01110, 0b00100, 0b00000};
byte degree[8] = {0b01100, 0b10010, 0b10010, 0b01100, 0b00000, 0b00000, 0b00000, 0b00000};
byte smile[8]  = {0b00000, 0b01010, 0b01010, 0b00000, 0b10001, 0b01110, 0b00000, 0b00000};
byte wifi[8]   = {0b00000, 0b01110, 0b10001, 0b00100, 0b01010, 0b00000, 0b00100, 0b00000};

const char* MSG = "  Dai hoc Da Lat - Khoa CNTT - Lab IoT ESP32-S3 + Wokwi  ";

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, heart); lcd.createChar(1, degree); lcd.createChar(2, smile); lcd.createChar(3, wifi);

  lcd.setCursor(0, 0); lcd.print("Xin chao ");
  lcd.write(0); lcd.write(2); lcd.write(3);
  lcd.setCursor(0, 1); lcd.print("Nhiet do: 25"); lcd.write(1); lcd.print("C");
  delay(2500);
  lcd.clear();
}

void loop() {
  // Hàng 0: chữ chạy (cửa sổ 16 ký tự trượt trên chuỗi dài)
  static int offset = 0; static unsigned long ts = 0;
  int len = strlen(MSG);
  if (millis() - ts > 300) {
    ts = millis();
    char buf[17];
    for (int i = 0; i < 16; i++) buf[i] = MSG[(offset + i) % len];
    buf[16] = 0;
    lcd.setCursor(0, 0); lcd.print(buf);
    offset = (offset + 1) % len;
  }
  // Hàng 1: thời gian chạy hh:mm:ss
  static unsigned long tu = 0;
  if (millis() - tu > 1000) {
    tu = millis();
    unsigned long s = millis() / 1000;
    char buf[17];
    snprintf(buf, sizeof(buf), "Uptime %02lu:%02lu:%02lu", s / 3600, (s / 60) % 60, s % 60);
    lcd.setCursor(0, 1); lcd.print(buf);
  }
}
