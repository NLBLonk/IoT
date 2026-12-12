/*
 * LAB 21 - Bai mo rong 2: RTC DS1307 cho phep AUTO theo khung 18:00-06:00 (UTC+7).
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

#include <RTClib.h>
#include <string.h>
#include <ctype.h>
constexpr uint16_t START_MINUTE = 18 * 60, END_MINUTE = 6 * 60;
constexpr uint32_t UTC_OFFSET = 7 * 3600;
RTC_DS1307 rtc;
DateTime localClock(2000, 1, 1, 0, 0, 0);
bool rtcPresent = false, clockReady = false, scheduleActive = false;
char input[40]; uint8_t inputLength = 0; bool inputOverflow = false;

bool inTimeWindow(uint16_t minute, uint16_t start, uint16_t end) {
  if (minute >= 1440 || start >= 1440 || end >= 1440 || start == end) return false;
  if (start < end) return minute >= start && minute < end;
  return minute >= start || minute < end; // Khung gio qua nua dem.
}

bool readClock() {
  clockReady = false; scheduleActive = false;
  if (!rtcPresent || !rtc.isrunning()) return false;
  DateTime utc = rtc.now();
  if (!utc.isValid() || utc.year() < 2024 || utc.year() > 2099) return false;
  DateTime local(utc.unixtime() + UTC_OFFSET);
  if (!local.isValid() || local.year() > 2099) return false;
  localClock = local; clockReady = true;
  scheduleActive = inTimeWindow(local.hour() * 60 + local.minute(), START_MINUTE, END_MINUTE);
  return true;
}

void applyControl() {
  int target = 0;
  if (mode == LampMode::ON) target = 255;
  else if (mode == LampMode::AUTO && clockReady && scheduleActive) target = logDuty(lux);
  writeDuty(target);
}

void draw() {
  showLux(); char line[32];
  if (!pwmReady) snprintf(line, sizeof(line), "LOI PWM LED!");
  else if (!clockReady) snprintf(line, sizeof(line), "RTC LOI Den:%3d%%", duty * 100 / 255);
  else snprintf(line, sizeof(line), "%02u:%02u %3d%% %s", localClock.hour(), localClock.minute(), duty * 100 / 255, scheduleActive ? "IN" : "OUT");
  printLine(1, line);
}

// Lenh TIME la gio Viet Nam, RTC luu UTC. Khong tu lay gio bien dich.
bool handleTimeCommand(const char* command) {
  if (strlen(command) != 24 || strncmp(command, "TIME ", 5) != 0) return false;
  if (command[9] != '-' || command[12] != '-' || command[15] != ' ' || command[18] != ':' || command[21] != ':') return false;
  for (uint8_t i = 5; i < 24; i++) {
    if (i == 9 || i == 12 || i == 15 || i == 18 || i == 21) continue;
    if (!isdigit((unsigned char)command[i])) return false;
  }
  int y, mo, d, h, mi, s;
  if (sscanf(command + 5, "%d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &s) != 6) return false;
  if (y < 2024 || y > 2099 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || s > 59) return false;
  DateTime requested(y, mo, d, h, mi, s);
  if (!requested.isValid()) return false;
  if (!rtcPresent) { Serial.println("LOI: khong tim thay RTC, khong the dat gio."); return true; }
  uint32_t utc = requested.unixtime() - UTC_OFFSET;
  rtc.adjust(DateTime(utc));
  bool ok = readClock();
  int32_t difference = int32_t(rtc.now().unixtime() - utc);
  if (ok && difference >= 0 && difference <= 2) Serial.printf("Da dat RTC UTC+7: %s\n", command + 5);
  else Serial.println("LOI ghi/doc lai RTC; chua xac nhan dat gio.");
  return true;
}

void updateSerial() {
  for (uint8_t i = 0; i < 32 && Serial.available(); i++) {
    char ch = char(Serial.read());
    if (ch == '\r' || ch == '\n') {
      input[inputLength] = '\0';
      if (inputOverflow || (inputLength && !handleTimeCommand(input))) Serial.println("Lenh sai: TIME YYYY-MM-DD HH:MM:SS (gio Viet Nam).");
      inputLength = 0; inputOverflow = false; applyControl(); draw();
    } else if (!inputOverflow) {
      if (inputLength < sizeof(input) - 1) input[inputLength++] = ch;
      else inputOverflow = true;
    }
  }
}

void setup() {
  initHardware(); rtcPresent = rtc.begin(&Wire); readClock();
  Serial.println("AUTO: 18:00-06:00 UTC+7 cho phep dim theo lux; ngoai gio tat. ON/OFF la thu cong.");
  Serial.println("RTC luu UTC. Thu nhanh: TIME 2026-10-21 17:59:50 hoac TIME 2026-10-22 05:59:50.");
  if (!clockReady) Serial.println("RTC chua hop le; AUTO giu den TAT.");
}

void loop() {
  uint32_t now = millis(); updateSerial();
  if (modePressed(now)) { applyControl(); draw(); }
  if (uint32_t(now - lastSample) < SAMPLE_MS) return;
  lastSample = now; lux = readLux(); readClock(); applyControl(); draw();
  if (clockReady) Serial.printf("%04u-%02u-%02u %02u:%02u:%02u UTC+7 | ", localClock.year(), localClock.month(), localClock.day(), localClock.hour(), localClock.minute(), localClock.second());
  else Serial.printf("RTC LOI | ");
  Serial.printf("lux=%.2f duty=%d mode=%s schedule=%s\n", lux, duty, modeName(), scheduleActive ? "IN" : "OUT");
}
