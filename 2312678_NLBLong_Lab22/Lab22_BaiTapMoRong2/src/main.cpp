/* LAB 22 - MO RONG 2: DHT22 bu nhiet do cho HC-SR04.
 * v(m/s) = 331.4 + 0.6*T(C). DATA DHT22 -> GPIO15 (Wokwi ESP32-S3).
 */
#include "lab22_common.h"
#include <DHTesp.h>
#include <math.h>

static const uint8_t PIN_DHT = 15;
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHTesp dht;
Lab22Alarm alarm22;
float temperatureC = 25.0f; // Tam su dung den khi DHT22 doc duoc.
float distanceCm = -1.0f;
uint32_t lastEchoUs = 0;
uint32_t lastDht = 0;
uint32_t lastMeasure = 0;
uint32_t lastDisplay = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);
  alarm22.begin();
  Wire.begin(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
  dht.setup(PIN_DHT, DHTesp::DHT22);
  lcdLine(lcd, 0, "DHT22 + HC-SR04");
  lcdLine(lcd, 1, "Cho cam bien...");
  Serial.print("LAB22 MR2 - Bu van toc am thanh theo nhiet do\r\n");
}

void loop() {
  uint32_t now = millis();
  if (now - lastDht >= 2200U) {
    lastDht = now;
    const TempAndHumidity reading = dht.getTempAndHumidity();
    const float temp = reading.temperature;
    if (!isnan(temp) && temp > -40.0f && temp < 85.0f) {
      temperatureC = temp;
      Serial.printf("DHT22 OK | T:%.1f C | v:%.1f m/s\r\n",
                    temperatureC, 331.4f + 0.6f * temperatureC);
    } else {
      Serial.printf("DHT22 loi doc (%s), dung nhiet do gan nhat\r\n",
                    dht.getStatusString());
    }
  }
  const float speedMps = 331.4f + 0.6f * temperatureC;
  if (now - lastMeasure >= 120U) {
    lastMeasure = now;
    lastEchoUs = readEchoMicroseconds();
    distanceCm = echoToCm(lastEchoUs, speedMps);
  }
  alarm22.parking(distanceCm);
  if (now - lastDisplay >= 450U) {
    lastDisplay = now;
    char line[17];
    if (distanceCm <= 0.0f) lcdLine(lcd, 0, "Ngoai tam do");
    else {
      snprintf(line, sizeof(line), "Cach:%6.1f cm", distanceCm);
      lcdLine(lcd, 0, line);
    }
    snprintf(line, sizeof(line), "T:%4.1f v:%5.1f", temperatureC, speedMps);
    lcdLine(lcd, 1, line);
    Serial.printf("T:%.1f C | v:%.1f m/s | Echo:%lu us | d:%.2f cm\r\n",
                  temperatureC, speedMps, (unsigned long)lastEchoUs, distanceCm);
  }
}
