/*
 * LAB 26 - DS18B20 (1-Wire) + relay: bộ điều nhiệt có trễ (hysteresis)
 * DS18B20 DQ GPIO14 (R kéo lên 4k7) | Relay IN GPIO39 (máy sưởi) | Biến trở GPIO1: nhiệt độ đặt 15..35 °C | LCD
 */
#include <Arduino.h>
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>

#define ONE_WIRE_PIN 14
#define RELAY_PIN 39
#define POT_PIN 1
const float HYST = 0.5;          // ±0.5 °C

OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature sensors(&oneWire);
LiquidCrystal_I2C lcd(0x27, 16, 2);
bool heaterOn = false;
float tempC = NAN;

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT); digitalWrite(RELAY_PIN, LOW);
  sensors.begin();
  sensors.setResolution(12);
  sensors.setWaitForConversion(false);   // không chặn 750 ms
  sensors.requestTemperatures();
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  Serial.printf("Tim thay %d cam bien DS18B20\n", sensors.getDeviceCount());
}

void loop() {
  static unsigned long tr = millis();
  if (millis() - tr >= 800) {            // chuyển đổi 12 bit cần ~750 ms
    tr = millis();
    float t = sensors.getTempCByIndex(0);
    if (t != DEVICE_DISCONNECTED_C) tempC = t;
    sensors.requestTemperatures();
  }
  float setpoint = 15 + analogRead(POT_PIN) * 20.0 / 4095;

  if (!isnan(tempC)) {
    if (!heaterOn && tempC < setpoint - HYST) heaterOn = true;
    else if (heaterOn && tempC > setpoint + HYST) heaterOn = false;
  }
  digitalWrite(RELAY_PIN, heaterOn);

  static unsigned long tl = 0;
  if (millis() - tl > 400) {
    tl = millis();
    lcd.setCursor(0, 0); lcd.printf("T:%5.2fC Dat:%4.1f", tempC, setpoint);
    lcd.setCursor(0, 1); lcd.printf("Suoi: %s        ", heaterOn ? "BAT" : "TAT");
    Serial.printf("temp:%.2f setpoint:%.1f heater:%d\n", tempC, setpoint, heaterOn ? 1 : 0);
  }
}
