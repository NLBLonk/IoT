/*
 * LAB 19 - Bai mo rong 3: Buzzer canh bao nhiet do co hysteresis.
 * DHT22 DATA14 | LCD SDA41/SCL40 | LED17 | Buzzer (+)18, (-)GND.
 * BAT khi T >= 32 C; TAT khi T <= 30 C; giu trang thai trong (30,32).
 * "Tre" la hai nguong nhiet do, khong phai cho bang delay().
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <esp_arduino_version.h>
#include <math.h>

constexpr uint8_t DHT_PIN = 14, LED_PIN = 17, BUZZER_PIN = 18, BUZZER_CH = 6;
constexpr uint32_t SAMPLE_MS = 2000;
constexpr float ALARM_ON = 32.0f, ALARM_OFF = 30.0f;
constexpr uint32_t BUZZER_HZ = 2000;
DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);
uint32_t lastRead = 0;
bool alarmOn = false, buzzerReady = false;

void printLine(uint8_t row, const char* text) {
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16; i++) lcd.print(' ');
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16 && text[i]; i++) lcd.print(text[i]);
}

void writeBuzzer(bool on) {
  if (!buzzerReady) return;
  // PWM 2 kHz, 10 bit: duty 512 ~ 50%; duty 0 de tat am.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(BUZZER_PIN, on ? 512 : 0);
#else
  ledcWrite(BUZZER_CH, on ? 512 : 0);
#endif
}

void updateAlarm(float c) {
  if (!isfinite(c) || c < -40 || c > 80) return;
  bool next = alarmOn;
  if (c >= ALARM_ON) next = true;
  else if (c <= ALARM_OFF) next = false;
  if (next == alarmOn) return;
  alarmOn = next; writeBuzzer(alarmOn);
  Serial.printf("Hysteresis: canh bao %s tai %.1f C\n", alarmOn ? "BAT" : "TAT", c);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT); digitalWrite(LED_PIN, LOW);
  pinMode(BUZZER_PIN, OUTPUT); digitalWrite(BUZZER_PIN, LOW);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  buzzerReady = ledcAttachChannel(BUZZER_PIN, BUZZER_HZ, 10, BUZZER_CH);
#else
  buzzerReady = ledcSetup(BUZZER_CH, BUZZER_HZ, 10) > 0;
  if (buzzerReady) ledcAttachPin(BUZZER_PIN, BUZZER_CH);
#endif
  writeBuzzer(false);
  if (!buzzerReady) Serial.println("LOI: khong khoi tao duoc PWM buzzer!");
  Wire.begin(41, 40); lcd.init(); lcd.backlight(); dht.begin(); lastRead = millis();
  printLine(0, "LAB19: HYSTERESIS");
  printLine(1, buzzerReady ? "ON>=32 OFF<=30" : "LOI PWM BUZZER!");
}

void loop() {
  uint32_t now = millis();
  if (uint32_t(now - lastRead) < SAMPLE_MS) return;
  lastRead = now;
  float h = dht.readHumidity(), c = dht.readTemperature();
  if (!isfinite(c) || !isfinite(h) || c < -40 || c > 80 || h < 0 || h > 100) {
    printLine(0, "Loi cam bien!");
    printLine(1, !buzzerReady ? "LOI PWM BUZZER!" : alarmOn ? "Giu buzzer: BAT" : "Giu buzzer: TAT");
    Serial.println("Loi DHT22; giu trang thai LED/buzzer, khong xoa canh bao bang mau loi.");
    return;
  }
  float hi = dht.computeHeatIndex(c, h, false);
  updateAlarm(c);
  digitalWrite(LED_PIN, c >= ALARM_ON); // LED giu nguong 32 C cua bai goc.
  char line[40];
  snprintf(line, sizeof(line), "T:%.1fC H:%.0f%%", c, h); printLine(0, line);
  if (buzzerReady) snprintf(line, sizeof(line), "HI:%.1f BZ:%s", hi, alarmOn ? "ON" : "OFF");
  else snprintf(line, sizeof(line), "LOI PWM BUZZER!");
  printLine(1, line);
  Serial.printf("T=%.1f C | H=%.1f %% | HI=%.1f C | LED=%s | Buzzer=%s\n", c, h, hi, c >= ALARM_ON ? "ON" : "OFF", !buzzerReady ? "LOI PWM" : alarmOn ? "ON" : "OFF");
}
