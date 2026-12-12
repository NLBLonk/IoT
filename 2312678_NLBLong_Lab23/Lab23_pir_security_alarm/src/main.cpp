/*
 * LAB 23 - HE THONG BAO TROM BANG CAM BIEN PIR
 * ESP32-S3 DevKitC
 *
 * PIR       : GPIO13
 * LED do    : GPIO17
 * Buzzer    : GPIO18
 * Nut ARM   : GPIO4 (INPUT_PULLUP)
 * LCD1602   : SDA GPIO41, SCL GPIO40
 *
 * FSM gom 4 trang thai:
 * DISARMED -> ARMING -> ARMED -> ALARM
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define PIR_PIN 13
#define LED_PIN 17
#define BUZZER  18
#define BTN_ARM 4

LiquidCrystal_I2C lcd(0x27, 16, 2);
enum AlarmState {DISARMED, ARMING, ARMED, ALARM};
AlarmState st = DISARMED;
unsigned long stT = 0, events = 0, lastEventSec = 0;
uint16_t currentTone = 0;

// Chuyen trang thai he thong
void setState(AlarmState s) {
  AlarmState oldState = st; st = s;
  stT = millis();
  const char* names[] = {"TAT BAO DONG   ", "CHUAN BI...    ", "DANG CANH GAC  ", "!! CO TROM !! "};
  lcd.setCursor(0, 0);
  lcd.print(names[s]);
  Serial.printf("Trang thai: %s\n", names[s]);
  if (s != ALARM) {
    // Chi goi noTone neu truoc do dang bao dong
    if (oldState == ALARM)  noTone(BUZZER);
    currentTone = 0;
    digitalWrite(LED_PIN, LOW);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT); pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER, OUTPUT); pinMode(BTN_ARM, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW); digitalWrite(BUZZER, LOW);
  Wire.begin(41, 40);
  lcd.init(); lcd.backlight(); lcd.clear();
  setState(DISARMED);
}

void loop() {
  // Xu ly nut ARM va chong doi phim
  static int lastButton = HIGH;
  static unsigned long lastDebounce = 0;
  int button = digitalRead(BTN_ARM);
  if (button != lastButton && millis() - lastDebounce > 50) {
    lastDebounce = millis(); lastButton = button;
    if (button == LOW) {
      if (st == DISARMED) setState(ARMING);
      else setState(DISARMED);
    }
  }

  bool motion = (digitalRead(PIR_PIN) == HIGH);

  // May trang thai FSM
  switch (st) {
    case DISARMED: break; // He thong dang tat
    case ARMING:
      // Cho 5 giay truoc khi canh gac
      if (millis() - stT >= 5000)  setState(ARMED);
      break;

    case ARMED:
      // Phat hien chuyen dong
      if (motion) {
        events++; lastEventSec = millis() / 1000;
        Serial.printf("Phat hien chuyen dong tai %lu giay\n", lastEventSec);
        setState(ALARM);
      }
      break;

    case ALARM: {
      // LED nhap nhay, coi doi tan so
      bool on = ((millis() / 250) % 2) != 0;
      uint16_t frequency = on ? 1800 : 1200;
      // Chi doi tan so khi can thiet
      if (frequency != currentTone) {
        tone(BUZZER, frequency);
        currentTone = frequency;
      }
      digitalWrite(LED_PIN, on ? HIGH : LOW);
      // Tu tro ve canh gac sau 10 giay
      // neu khong con chuyen dong
      if (millis() - stT >= 10000 && !motion) setState(ARMED);
      break;
    }
  }

  // Cap nhat dong 2 cua LCD
  static unsigned long lastLCD = 0;
  if (millis() - lastLCD >= 500) {
    lastLCD = millis();
    lcd.setCursor(0, 1);
    lcd.printf("Lan:%-3lu PIR:%s ", events, motion ? "ON " : "OFF");
  }
}