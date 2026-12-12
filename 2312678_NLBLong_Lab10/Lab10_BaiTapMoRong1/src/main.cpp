/*
 * LAB 10 - BAI TAP MO RONG 1: KY TU PIN 5 MUC
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LCD1602 I2C: 0x27, SDA GPIO41, SCL GPIO40.
 * Bien tro: SIG GPIO1 (ADC1), VCC 3V3, GND GND.
 * Xoay bien tro de xem 5 muc pin (0, 1, 2, 3, 4).
 * Tao 5 ky tu pin bang lcd.createChar(), doc ADC 12 bit.
 * Cap nhat LCD moi 100 ms bang millis(), khong chan loop().
 * Serial dung \r\n de hien thi muc pin.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define SDA_PIN 41
#define SCL_PIN 40
#define POT_PIN 1

LiquidCrystal_I2C lcd(0x27, 16, 2);

// CGRAM 0..4: pin 5 muc, 5: trai tim, 6: mat cuoi, 7: WiFi.
byte batteryIcons[5][8];
byte heart[8] = {0b00000,0b01010,0b11111,0b11111,0b11111,0b01110,0b00100,0b00000};
byte smile[8] = {0b00000,0b01010,0b01010,0b00000,0b10001,0b01110,0b00000,0b00000};
byte wifi[8]  = {0b00000,0b01110,0b10001,0b00100,0b01010,0b00000,0b00100,0b00000};

void createBatteryIcons() {
  // So hang mau den tu duoi len cho tung muc: 0%, 25%, 50%, 75%, 100%.
  const uint8_t filledRows[5] = {0, 1, 2, 4, 5};
  for (uint8_t level = 0; level < 5; level++) {
    batteryIcons[level][0] = 0b00100; // Cuc pin
    batteryIcons[level][1] = 0b01110; // Vien tren
    for (uint8_t row = 2; row <= 6; row++) {
      batteryIcons[level][row] = (row >= 7 - filledRows[level])
                                   ? 0b11111 : 0b10001;
    }
    batteryIcons[level][7] = 0b01110; // Vien duoi
    lcd.createChar(level, batteryIcons[level]);
  }
  lcd.createChar(5, heart);
  lcd.createChar(6, smile);
  lcd.createChar(7, wifi);
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init();
  lcd.backlight();
  createBatteryIcons();

  lcd.setCursor(0, 0); lcd.print("Xin chao ");
  lcd.write((uint8_t)5); lcd.write((uint8_t)6); lcd.write((uint8_t)7);
  lcd.setCursor(0, 1); lcd.print("Lab 10 - Pin ADC");
  delay(1500); // Chi dung khi hien man hinh chao.
  lcd.clear();
  Serial.print("LAB 10 - MO RONG 1: PIN 5 MUC\r\n");
}

void loop() {
  static unsigned long lastUpdate = 0;
  static int lastLevel = -1;
  if (millis() - lastUpdate < 100) return;
  lastUpdate = millis();

  int raw = analogRead(POT_PIN);
  int percent = (raw * 100L + 2047) / 4095;
  int level = (raw * 5L) / 4096; // Chia ADC thanh 5 khoang.
  level = constrain(level, 0, 4);

  // Xoa du ky tu cu, hien thi pin va phan tram tren dong 1.
  lcd.setCursor(0, 0); lcd.print("                ");
  lcd.setCursor(0, 0);
  lcd.print("PIN ");
  lcd.write((uint8_t)level);
  lcd.print(" "); lcd.print(percent); lcd.print("%");

  // Dong 2: gia tri ADC va muc pin (0..4).
  char line[17];
  snprintf(line, sizeof(line), "ADC:%4d L:%d/4", raw, level);
  lcd.setCursor(0, 1); lcd.print("                ");
  lcd.setCursor(0, 1); lcd.print(line);

  if (level != lastLevel) {
    lastLevel = level;
    Serial.printf("ADC=%4d | PIN=%d/4 | %d%%\r\n", raw, level, percent);
  }
}
