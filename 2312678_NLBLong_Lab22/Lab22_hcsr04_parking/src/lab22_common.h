/* LAB 22: Thu vien dung chung - HC-SR04, LCD, LED, buzzer.
 * Ho tro Arduino-ESP32 core 2.x va 3.x (LEDC API khac nhau).
 * GPIO: TRIG=13, ECHO=14, LED=17, BUZZER=18, SDA=41, SCL=40.
 */
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#if defined(__has_include)
#  if __has_include(<esp_arduino_version.h>)
#    include <esp_arduino_version.h>
#  endif
#endif

static const uint8_t PIN_TRIG = 13;
static const uint8_t PIN_ECHO = 14;
static const uint8_t PIN_LED = 17;
static const uint8_t PIN_BUZZER = 18;
static const uint8_t PIN_SDA = 41;
static const uint8_t PIN_SCL = 40;
static const uint8_t BUZZER_CHANNEL = 0; // Arduino-ESP32 2.x only

static inline uint32_t readEchoMicroseconds() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  return pulseIn(PIN_ECHO, HIGH, 30000UL); // Return 0 on timeout.
}

static inline float echoToCm(uint32_t echoUs, float speedMps = 343.0f) {
  return echoUs == 0 ? -1.0f : (float)echoUs * speedMps / 20000.0f;
}

static inline void lcdLine(LiquidCrystal_I2C &lcd, uint8_t row, const char* text) {
  char buffer[17];
  snprintf(buffer, sizeof(buffer), "%-16.16s", text);
  lcd.setCursor(0, row);
  lcd.print(buffer);
}

static inline void lcdBars(LiquidCrystal_I2C &lcd, uint8_t row, int bars) {
  if (bars < 0) bars = 0;
  if (bars > 16) bars = 16;
  lcd.setCursor(0, row);
  for (int i = 0; i < 16; ++i) {
    lcd.write((uint8_t)(i < bars ? 0xFF : ' '));
  }
}

class Lab22Alarm {
public:
  void begin() {
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ready = ledcAttach(PIN_BUZZER, 2000, 8);
#else
    ready = ledcSetup(BUZZER_CHANNEL, 2000, 8) > 0;
    if (ready) ledcAttachPin(PIN_BUZZER, BUZZER_CHANNEL);
#endif
    if (!ready) Serial.print("LOI: khong khoi tao duoc buzzer LEDC\r\n");
    setTone(0);
  }

  // Luu xe: >0 va <10cm keu lien tuc; [10,100)cm keu ngat quang.
  void parking(float distanceCm) {
    uint32_t frequency = 0;
    bool ledOn = false;
    if (distanceCm > 0.0f && distanceCm < 10.0f) {
      frequency = 2000;
      ledOn = true;
    } else if (distanceCm >= 10.0f && distanceCm < 100.0f) {
      const float fraction = (distanceCm - 10.0f) / 90.0f;
      const uint32_t cycle = 120U + (uint32_t)(fraction * 780.0f);
      const uint32_t half = (cycle / 2U) > 0 ? (cycle / 2U) : 1U;
      ledOn = ((millis() / half) % 2U) == 0U;
      frequency = ledOn ? 1500 : 0;
    }
    digitalWrite(PIN_LED, ledOn ? HIGH : LOW);
    setTone(frequency);
  }

  // Bon nuoc: 90-98% canh bao ngat quang; >=98% lien tuc.
  void waterLevel(float percent) {
    bool on = false;
    uint32_t frequency = 0;
    if (percent >= 98.0f) {
      on = true;
      frequency = 2000;
    } else if (percent >= 90.0f) {
      on = ((millis() / 250U) % 2U) == 0U;
      frequency = on ? 1600 : 0;
    }
    digitalWrite(PIN_LED, on ? HIGH : LOW);
    setTone(frequency);
  }

private:
  bool ready = false;
  uint32_t oldFrequency = UINT32_MAX;
  void setTone(uint32_t frequency) {
    if (frequency == oldFrequency) return;
    oldFrequency = frequency;
    if (!ready) return;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWriteTone(PIN_BUZZER, frequency);
#else
    ledcWriteTone(BUZZER_CHANNEL, frequency);
#endif
  }
};
