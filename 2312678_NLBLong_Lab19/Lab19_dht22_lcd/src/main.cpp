/*
 * LAB 19 - DHT22 đo nhiệt độ, độ ẩm, chỉ số nóng bức -> LCD1602
 * DHT22 DATA GPIO14 | LCD I2C SDA41/SCL40 | LED cảnh báo GPIO17
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

#define DHT_PIN 14
#define LED_PIN 17
#define TEMP_ALARM 32.0

DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);
byte degree[8] = {0b01100, 0b10010, 0b10010, 0b01100, 0, 0, 0, 0};

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();
  Wire.begin(41, 40);
  lcd.init(); lcd.backlight(); lcd.createChar(0, degree);
  lcd.print("DHT22 khoi dong");
}

void loop() {
  static unsigned long t = 0;
  if (millis() - t < 2000) return;        // DHT22 cần >= 2 s giữa 2 lần đọc
  t = millis();
  float h = dht.readHumidity();
  float c = dht.readTemperature();
  if (isnan(h) || isnan(c)) {
    Serial.println("Loi doc DHT22!");
    lcd.clear(); lcd.print("Loi cam bien!");
    return;
  }
  float hi = dht.computeHeatIndex(c, h, false);
  bool alarm = c >= TEMP_ALARM;
  digitalWrite(LED_PIN, alarm);

  lcd.clear();
  lcd.setCursor(0, 0); lcd.printf("T:%.1f", c); lcd.write(0); lcd.printf("C H:%.0f%%", h);
  lcd.setCursor(0, 1); lcd.printf("HI:%.1f", hi); lcd.write(0); lcd.print(alarm ? "C NONG!" : "C OK");
  Serial.printf("T=%.1f C  H=%.1f %%  HeatIndex=%.1f C %s\n", c, h, hi, alarm ? "[CANH BAO]" : "");
}
