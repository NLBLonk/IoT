/*
 * LAB 21 - Bai mo rong 1: Hysteresis 400/500 lux, PWM log, nut MODE chong doi 40 ms.
 * LDR2 | LED17 | MODE4 | LCD SDA41/SCL40.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <esp_arduino_version.h>
#include <math.h>

constexpr uint8_t LDR_PIN = 2, LED_PIN = 17, BTN_PIN = 4, PWM_CH = 0;
constexpr uint32_t SAMPLE_MS = 300;
constexpr float GAMMA = 0.7f, RL10 = 50.0f;
enum class LampMode : uint8_t { AUTO, ON, OFF };
LampMode mode = LampMode::AUTO;
LiquidCrystal_I2C lcd(0x27, 16, 2);
float lux = NAN;
int duty = 0;
bool pwmReady = false, adcSaturated = false;
bool lastButton = HIGH, stableButton = HIGH;
uint32_t buttonChanged = 0, lastSample = 0;

const char* modeName() {
  return mode == LampMode::AUTO ? "AUTO" : mode == LampMode::ON ? "ON" : "OFF";
}

// Cau phan ap module Wokwi: LDR noi tiep R co dinh 10k.
// Dung ti so ADC de quy doi dung khi cap 3.3 V, ADC 12 bit.
float adcToLux(float a) {
  if (!isfinite(a) || a < 0 || a > 4095) return NAN;
  if (a < 1) a = 1;
  if (a > 4094) a = 4094;
  float r = 10000.0f * a / (4095.0f - a);
  return powf(RL10 * 1000.0f * powf(10.0f, GAMMA) / r, 1.0f / GAMMA);
}

float readLux() {
  int a = analogRead(LDR_PIN);
  adcSaturated = a == 0 || a == 4095;
  return adcToLux(a);
}

int logDuty(float value) {
  if (!isfinite(value) || value < 0) return 0;
  if (value <= 10) return 255;
  if (value >= 500) return 0;
  return int(lroundf(255.0f * (1.0f - log10f(value / 10.0f) / log10f(50.0f))));
}

void writeDuty(int value) {
  if (value < 0) value = 0;
  if (value > 255) value = 255;
  duty = pwmReady ? value : 0;
  if (!pwmReady) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LED_PIN, duty);
#else
  ledcWrite(PWM_CH, duty);
#endif
}

bool modePressed(uint32_t now) {
  bool raw = digitalRead(BTN_PIN);
  if (raw != lastButton) { lastButton = raw; buttonChanged = now; }
  if (raw != stableButton && uint32_t(now - buttonChanged) >= 40) {
    stableButton = raw;
    if (stableButton == LOW) {
      mode = LampMode((uint8_t(mode) + 1) % 3);
      Serial.printf("MODE=%s\n", modeName()); return true;
    }
  }
  return false;
}

void printLine(uint8_t row, const char* text) {
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16; i++) lcd.print(' ');
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16 && text[i]; i++) lcd.print(text[i]);
}

void showLux() {
  char line[40];
  if (!isfinite(lux)) snprintf(line, sizeof(line), "Lux: N/A    %-4s", modeName());
  else if (lux < 10000) snprintf(line, sizeof(line), "Lux:%8.1f%-4s", lux, modeName());
  else if (lux < 1000000) snprintf(line, sizeof(line), "Lux:%7.1fk%-4s", lux / 1000, modeName());
  else snprintf(line, sizeof(line), "Lux:%7.2fM%-4s", lux / 1000000, modeName());
  printLine(0, line);
}

void initHardware() {
  Serial.begin(115200); analogReadResolution(12);
  pinMode(BTN_PIN, INPUT_PULLUP); pinMode(LED_PIN, OUTPUT); digitalWrite(LED_PIN, LOW);
  lastButton = stableButton = digitalRead(BTN_PIN); buttonChanged = millis();
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  pwmReady = ledcAttachChannel(LED_PIN, 5000, 8, PWM_CH);
#else
  pwmReady = ledcSetup(PWM_CH, 5000, 8) > 0;
  if (pwmReady) ledcAttachPin(LED_PIN, PWM_CH);
#endif
  writeDuty(0);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  printLine(0, "LAB21: LDR LIGHT"); printLine(1, pwmReady ? "Dang cho mau..." : "LOI PWM LED!");
  if (!pwmReady) Serial.println("LOI: khong khoi tao duoc PWM LED.");
  lastSample = millis();
}

constexpr float LUX_ON = 400.0f, LUX_OFF = 500.0f;
constexpr int MIN_ON_DUTY = 13; // Khoang 5%, tranh PWM ve 0 trong vung tre.
bool autoEnabled = false;

void updateHysteresis(float value) {
  if (!isfinite(value)) return;
  if (value <= LUX_ON) autoEnabled = true;
  else if (value >= LUX_OFF) autoEnabled = false;
}

void applyControl() {
  int target = 0;
  if (mode == LampMode::ON) target = 255;
  else if (mode == LampMode::AUTO && isfinite(lux) && autoEnabled) {
    target = logDuty(lux);
    if (target < MIN_ON_DUTY) target = MIN_ON_DUTY;
  }
  writeDuty(target);
}

void draw() {
  showLux(); char line[32];
  if (!pwmReady) snprintf(line, sizeof(line), "LOI PWM LED!");
  else snprintf(line, sizeof(line), "Den:%3d%% H:%s", duty * 100 / 255, autoEnabled ? "ON" : "OFF");
  printLine(1, line);
}

void setup() {
  initHardware(); Serial.println("Hysteresis AUTO: BAT <=400 lux; TAT >=500 lux; giu trang thai o giua.");
}

void loop() {
  uint32_t now = millis();
  if (modePressed(now)) { applyControl(); draw(); }
  if (uint32_t(now - lastSample) < SAMPLE_MS) return;
  lastSample = now; lux = readLux(); updateHysteresis(lux); applyControl(); draw();
  Serial.printf("lux=%.2f duty=%d mode=%s latch=%s%s\n", lux, duty, modeName(), autoEnabled ? "ON" : "OFF", adcSaturated ? " [ADC cham bien]" : "");
}
