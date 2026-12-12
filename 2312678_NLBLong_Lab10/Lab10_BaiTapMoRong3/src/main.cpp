/*
 * LAB 10 - BAI TAP MO RONG 3: I2C SCANNER
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LCD1602 I2C: 0x27, SDA GPIO41, SCL GPIO40.
 * Quet dia chi I2C 0x01..0x7E, in dia chi tim thay tren Serial.
 * Sau moi 10 giay quet lai; LCD van chay chu va dem uptime.
 * Su dung Wire.beginTransmission()/endTransmission().
 * Serial dung \r\n. Khong doi mach so voi Lab goc.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define SDA_PIN 41
#define SCL_PIN 40
LiquidCrystal_I2C lcd(0x27, 16, 2);

byte heart[8]  = {0b00000,0b01010,0b11111,0b11111,0b11111,0b01110,0b00100,0b00000};
byte degree[8] = {0b01100,0b10010,0b10010,0b01100,0b00000,0b00000,0b00000,0b00000};
byte smile[8]  = {0b00000,0b01010,0b01010,0b00000,0b10001,0b01110,0b00000,0b00000};
byte wifi[8]   = {0b00000,0b01110,0b10001,0b00100,0b01010,0b00000,0b00100,0b00000};

const char* MSG = "  Dai hoc Da Lat - Khoa CNTT - Lab IoT ESP32-S3 + Wokwi  ";
unsigned long lastScanTime = 0;

// I2C scanner: khong gui du lieu den LCD, chi kiem tra phan hoi ACK.
void scanI2C() {
  uint8_t found = 0;
  Serial.print("\r\n==> Bat dau quet I2C (SDA 41, SCL 40)\r\n");
  for (uint8_t address = 1; address <= 126; address++) {
    Wire.beginTransmission(address);
    uint8_t error = Wire.endTransmission();
    if (error == 0) {
      found++;
      Serial.printf("Tim thay thiet bi I2C tai 0x%02X\r\n", address);
    }
  }
  if (found == 0) Serial.print("Khong tim thay thiet bi I2C\r\n");
  Serial.printf("Tong so thiet bi: %u\r\n", found);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, heart); lcd.createChar(1, degree);
  lcd.createChar(2, smile); lcd.createChar(3, wifi);

  lcd.setCursor(0, 0); lcd.print("Xin chao ");
  lcd.write((uint8_t)0); lcd.write((uint8_t)2); lcd.write((uint8_t)3);
  lcd.setCursor(0, 1); lcd.print("Nhiet do: 25"); lcd.write((uint8_t)1); lcd.print("C");
  delay(2500);
  lcd.clear();
  scanI2C();
  lastScanTime = millis();
}

void loop() {
  // Quet lai dinh ky, LCD tiep tuc hoat dong nhu bai goc.
  if (millis() - lastScanTime >= 10000) {
    lastScanTime = millis();
    scanI2C();
  }

  static int offset = 0;
  static unsigned long ts = 0;
  int len = strlen(MSG);
  if (millis() - ts > 300) {
    ts = millis();
    char buf[17];
    for (int i = 0; i < 16; i++) buf[i] = MSG[(offset + i) % len];
    buf[16] = 0;
    lcd.setCursor(0, 0); lcd.print(buf);
    offset = (offset + 1) % len;
  }

  static unsigned long tu = 0;
  if (millis() - tu > 1000) {
    tu = millis();
    unsigned long s = millis() / 1000;
    char buf[17];
    unsigned int hh = (unsigned int)((s / 3600) % 100);
    unsigned int mm = (unsigned int)((s / 60) % 60);
    unsigned int ss = (unsigned int)(s % 60);
    snprintf(buf, sizeof(buf), "Uptime %02u:%02u:%02u", hh, mm, ss);
    lcd.setCursor(0, 1); lcd.print(buf);
  }
}
