/*
 * LAB 19 - Bai mo rong 1: Tinh diem suong (dew point).
 * ESP32-S3 | DHT22 DATA14 | LCD SDA41/SCL40 | LED17.
 * Doc moi 2 s; dong 2 luan phien Heat Index va Dew Point.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <math.h>

constexpr uint8_t DHT_PIN = 14, LED_PIN = 17;
constexpr uint32_t SAMPLE_MS = 2000;
constexpr float TEMP_ALARM = 32.0f;
DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);
uint32_t lastRead = 0;
bool showDew = false;

void printLine(uint8_t row, const char* text) {
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16; i++) lcd.print(' ');
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16 && text[i]; i++) lcd.print(text[i]);
}

// Xap xi Magnus tren nuoc: T do C, RH %. RH=0 khong co DP huu han.
float dewPoint(float c, float h) {
  if (!isfinite(c) || !isfinite(h) || c < -40 || c > 80 || h <= 0 || h > 100) return NAN;
  const float a = 17.62f, b = 243.12f;
  float gamma = logf(h / 100.0f) + a * c / (b + c);
  return b * gamma / (a - gamma);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT); digitalWrite(LED_PIN, LOW);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  dht.begin(); lastRead = millis();
  printLine(0, "LAB19: DEW POINT"); printLine(1, "Doi DHT22 2 s...");
}

void loop() {
  uint32_t now = millis();
  if (uint32_t(now - lastRead) < SAMPLE_MS) return;
  lastRead = now;
  float h = dht.readHumidity(), c = dht.readTemperature();
  if (!isfinite(c) || !isfinite(h) || c < -40 || c > 80 || h < 0 || h > 100) {
    printLine(0, "Loi cam bien!"); printLine(1, "Cho lan doc moi");
    Serial.println("Loi DHT22; giu nguyen LED, khong tinh DP tu mau loi.");
    return;
  }
  float hi = dht.computeHeatIndex(c, h, false), dp = dewPoint(c, h);
  digitalWrite(LED_PIN, c >= TEMP_ALARM);
  char line[40];
  snprintf(line, sizeof(line), "T:%.1fC H:%.0f%%", c, h); printLine(0, line);
  if (showDew) {
    if (isfinite(dp)) snprintf(line, sizeof(line), "DP:%.1fC", dp);
    else snprintf(line, sizeof(line), "DP:N/A RH=0%%");
  } else snprintf(line, sizeof(line), "HI:%.1fC %s", hi, c >= TEMP_ALARM ? "NONG" : "OK");
  printLine(1, line); showDew = !showDew;
  Serial.printf("T=%.1f C | H=%.1f %% | HI=%.1f C | ", c, h, hi);
  if (isfinite(dp)) Serial.printf("DewPoint=%.2f C\n", dp);
  else Serial.println("DewPoint=N/A (RH=0%, khong tinh log(0))");
}
