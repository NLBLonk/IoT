/*
 * LAB 10 - BAI TAP MO RONG 2: IN SO LON CHIEM 2 DONG
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LCD1602 I2C: 0x27, SDA GPIO41, SCL GPIO40.
 * Dung 6 ky tu CGRAM tao cac thanh cua so 7 doan.
 * Ham printBigDigit() ve moi chu so bang 3 cot x 2 dong.
 * Hien thi 4 chu so dem giay (0000..9999), cap nhat moi giay.
 * Su dung millis() trong loop(); Serial dung \r\n.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define SDA_PIN 41
#define SCL_PIN 40
LiquidCrystal_I2C lcd(0x27, 16, 2);

// 6 mang diem anh CGRAM: tren, giua, tren+giua, duoi, trai, phai.
byte segTop[8]    = {0b11111,0b11111,0,0,0,0,0,0};
byte segMiddle[8] = {0,0,0,0,0,0,0b11111,0b11111};
byte segTopMid[8] = {0b11111,0b11111,0,0,0,0,0b11111,0b11111};
byte segBottom[8] = {0,0,0,0,0,0,0b11111,0b11111};
byte segLeft[8]   = {0b11000,0b11000,0b11000,0b11000,0b11000,0b11000,0b11000,0b11000};
byte segRight[8]  = {0b00011,0b00011,0b00011,0b00011,0b00011,0b00011,0b00011,0b00011};

// Ma 7 doan (A tren, B phai tren, C phai duoi, D duoi,
// E trai duoi, F trai tren, G giua).
enum SegBits { A=1, B=2, C=4, D=8, E=16, F=32, G=64 };
const uint8_t DIGIT_SEGMENTS[10] = {
  A|B|C|D|E|F,    // 0
  B|C,            // 1
  A|B|D|E|G,      // 2
  A|B|C|D|G,      // 3
  B|C|F|G,        // 4
  A|C|D|F|G,      // 5
  A|C|D|E|F|G,    // 6
  A|B|C,          // 7
  A|B|C|D|E|F|G,  // 8
  A|B|C|D|F|G     // 9
};

// Ve 1 chu so tai cot x, chi su dung 2 hang cua LCD.
void printBigDigit(uint8_t digit, uint8_t x) {
  if (digit > 9 || x > 13) return;
  uint8_t s = DIGIT_SEGMENTS[digit];

  lcd.setCursor(x, 0);
  if (s & F) lcd.write((uint8_t)4); else lcd.print(' ');
  if ((s & A) && (s & G)) lcd.write((uint8_t)2);
  else if (s & A) lcd.write((uint8_t)0);
  else if (s & G) lcd.write((uint8_t)1);
  else lcd.print(' ');
  if (s & B) lcd.write((uint8_t)5); else lcd.print(' ');

  lcd.setCursor(x, 1);
  if (s & E) lcd.write((uint8_t)4); else lcd.print(' ');
  if (s & D) lcd.write((uint8_t)3); else lcd.print(' ');
  if (s & C) lcd.write((uint8_t)5); else lcd.print(' ');
}

void printBigNumber(unsigned int value) {
  value %= 10000;
  lcd.clear();
  for (uint8_t i = 0; i < 4; i++) {
    unsigned int divisor = (i == 0) ? 1000 : (i == 1) ? 100 : (i == 2) ? 10 : 1;
    uint8_t digit = (value / divisor) % 10;
    printBigDigit(digit, i * 4);
  }
}

unsigned long countStart = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init(); lcd.backlight();
  lcd.createChar(0, segTop);
  lcd.createChar(1, segMiddle);
  lcd.createChar(2, segTopMid);
  lcd.createChar(3, segBottom);
  lcd.createChar(4, segLeft);
  lcd.createChar(5, segRight);

  lcd.setCursor(0, 0); lcd.print("BIG DIGITS - LAB10");
  lcd.setCursor(0, 1); lcd.print("Dem giay: 0000");
  delay(1500); // Man hinh chao ngan, giong bai goc.
  countStart = millis();
  printBigNumber(0);
  Serial.print("LAB 10 - MO RONG 2: SO LON 2 DONG\r\n");
}

void loop() {
  static unsigned long lastShown = 0;
  unsigned long seconds = (millis() - countStart) / 1000;
  if (seconds != lastShown) {
    lastShown = seconds;
    printBigNumber(seconds % 10000);
    Serial.printf("Uptime: %lu s | So lon: %04lu\r\n", seconds, seconds % 10000);
  }
}
