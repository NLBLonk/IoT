/*
 * Lab 25 - BTMR3: Dieu khien relay theo lich tuan
 * ESP32-S3 + DS1307 + LCD1602 + Buzzer + NVS
 *
 * I2C: SDA=41, SCL=40
 * Buzzer=18, SET=4, +H=5, +M=6
 * Relay=39, LED bao trang thai=17
 *
 * Lich hoat dong:
 * Thu 2 - Thu 6: BAT luc 08:00, TAT luc 17:00
 * Thu 7 - Chu nhat: TAT ca ngay
 */

#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

#define BUZZER_PIN 18
#define BUZZER_CHANNEL 4
#define BTN_SET 4
#define BTN_H 5
#define BTN_M 6
#define RELAY_PIN 39
#define RELAY_LED_PIN 17

RTC_DS1307 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences prefs;

const uint8_t buttonPins[3] = {BTN_SET, BTN_H, BTN_M};
const char *DOW[] = {"CN", "T2", "T3", "T4", "T5", "T6", "T7"};

uint8_t alarmH = 6;
uint8_t alarmM = 30;

bool setting = false;
bool ringing = false;
bool relayOn = false;

int previousRelay = -1;
uint32_t lastAlarmMinute = 0;
uint8_t previousDuty = 255;

// Hien thi du 16 ky tu tren LCD.
void printRow(uint8_t row, const char *text) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16.16s", text);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

// Chong doi phim 45 ms.
bool pressed(uint8_t i) {
  static int rawLast[3] = {HIGH, HIGH, HIGH};
  static int stable[3] = {HIGH, HIGH, HIGH};
  static uint32_t lastChange[3] = {0, 0, 0};
  int raw = digitalRead(buttonPins[i]);
  uint32_t ms = millis();

  if (raw != rawLast[i]) {
    rawLast[i] = raw;
    lastChange[i] = ms;
  }

  if (raw != stable[i] && ms - lastChange[i] >= 45) {
    stable[i] = raw;
    return raw == LOW;
  }
  return false;
}

// Dieu khien buzzer bang PWM, tranh loi LEDC.
void updateBuzzer() {
  uint8_t duty = (ringing && (millis() / 250U) % 2U == 0U) ? 128 : 0;
  if (duty != previousDuty) {
    ledcWrite(BUZZER_CHANNEL, duty);
    previousDuty = duty;
  }
}

// Luu gio bao thuc vao NVS.
void saveAlarm() {
  if (prefs.begin("alarm25", false)) {
    prefs.putUChar("h", alarmH);
    prefs.putUChar("m", alarmM);
    prefs.end();

    Serial.printf( "[NVS] Da luu bao thuc %02u:%02u\n", alarmH, alarmM);
  } else {
    Serial.println("[NVS] Khong mo duoc bo nho");
  }
}

// Kich hoat bao thuc.
void startAlarm(const DateTime &now) {
  ringing = true;
  setting = false;

  Serial.printf( "[ALARM] GIO HEN - %04u-%02u-%02u %02u:%02u:%02u\n",
    now.year(), now.month(), now.day(),
    now.hour(), now.minute(), now.second());
}

// Xac dinh relay co duoc phep BAT hay khong.
bool shouldRelayOn(const DateTime &now) {
  uint8_t dow = now.dayOfTheWeek();
  // 0=CN, 1=T2, 2=T3, ..., 6=T7
  bool weekday = (dow >= 1 && dow <= 5);
  bool workingHours = (now.hour() >= 8 && now.hour() < 17);
  return weekday && workingHours;
}

// Dieu khien relay theo lich RTC.
void serviceRelay(const DateTime &now) {
  relayOn = shouldRelayOn(now);
  // Module relay Wokwi da cau hinh kich HIGH.
  digitalWrite(RELAY_PIN, relayOn ? HIGH : LOW);
  // LED hien thi trang thai relay.
  digitalWrite(RELAY_LED_PIN, relayOn ? HIGH : LOW);
  // Chi in Terminal khi trang thai thay doi.
  if (int(relayOn) != previousRelay) {
    previousRelay = int(relayOn);
    Serial.printf( "[RELAY] %s | %s %02u:%02u:%02u\n", relayOn ? "ON" : "OFF",
      DOW[now.dayOfTheWeek()], now.hour(), now.minute(), now.second());
  }
}

// Cap nhat LCD.
void drawLCD(const DateTime &now) {
  char row0[25];
  char row1[25];
  if (setting) {
    snprintf(row0, sizeof(row0), "DAT GIO BAO THUC");
    snprintf(row1, sizeof(row1), "%02u:%02u SET=LUU", alarmH, alarmM);

  } else if (ringing) {
    snprintf(row0, sizeof(row0), "BAO THUC! +M:TAT");
    snprintf(row1, sizeof(row1), "%02u:%02u:%02u", now.hour(), now.minute(), now.second());

  } else {
    snprintf(row0, sizeof(row0), "%s %02u/%02u/%04u",
      DOW[now.dayOfTheWeek()],now.day(), now.month(), now.year());

    // Ky tu cuoi:
    // 1 = Relay BAT
    // 0 = Relay TAT
    // Dinh dang vua du 16 ky tu LCD.
    snprintf(row1, sizeof(row1), "%02u:%02u:%02u A%02u:%02u%c",
      now.hour(), now.minute(), now.second(), alarmH, alarmM, relayOn ? '1' : '0');
  }
  printRow(0, row0);
  printRow(1, row1);
}

void setup() {
  Serial.begin(115200);
  // Khoi tao nut nhan.
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }

  // Khoi tao buzzer PWM.
  ledcSetup(BUZZER_CHANNEL, 2500, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
  ledcWrite(BUZZER_CHANNEL, 0);
  previousDuty = 0;

  // Khoi tao relay va LED bao trang thai.
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(RELAY_LED_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(RELAY_LED_PIN, LOW);

  // Khoi tao LCD va RTC DS1307.
  Wire.begin(41, 40);
  lcd.init();
  lcd.backlight();

  if (!rtc.begin(&Wire)) {
    printRow(0, "LOI RTC DS1307");
    Serial.println("[RTC] Khong tim thay DS1307");
    while (true) {
      delay(1000);
    }
  }

  if (!rtc.isrunning()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    Serial.println("[RTC] Da khoi tao thoi gian");
  }

  // Doc gio bao thuc tu NVS.
  bool saved = false;
  if (prefs.begin("alarm25", false)) {
    saved = prefs.isKey("h") && prefs.isKey("m");
    if (saved) {
      alarmH = prefs.getUChar("h", 6);
      alarmM = prefs.getUChar("m", 30);
    }
    prefs.end();
  }

  if (!saved || alarmH > 23 || alarmM > 59) {
    DateTime next(rtc.now().unixtime() + 60U);
    alarmH = next.hour();
    alarmM = next.minute();
  }

  Serial.printf("[RTC] OK, bao thuc %02u:%02u\n", alarmH, alarmM);
  Serial.println("[BTMR3] Lich dieu khien relay:");
  Serial.println("[BTMR3] T2-T6: BAT 08:00, TAT 17:00");
  Serial.println("[BTMR3] T7-CN: TAT ca ngay");
}

void loop() {
  DateTime now = rtc.now();
  bool keySet = pressed(0);
  bool keyH = pressed(1);
  bool keyM = pressed(2);

  // SET: Vao/lưu cai dat hoac huy bao thuc.
  if (keySet) {
    if (ringing) {
      ringing = false;
      Serial.println("[ALARM] Da huy bang SET");

    } else {
      setting = !setting;
      if (!setting) saveAlarm();
      Serial.println(setting ? "[SET] Vao cai dat" : "[SET] Luu va thoat");
    }
  }

  // +H: Tang gio bao thuc.
  if (keyH && setting) {
    alarmH = (alarmH + 1) % 24;
  }

  // +M: Tang phut hoac tat chuong.
  if (keyM) {
    if (ringing) {
      ringing = false;
      Serial.println("[ALARM] Da tat bang +M");
    } else if (setting) {
      alarmM = (alarmM + 1) % 60;
    }
  }

  // Kiem tra bao thuc theo gio da cai dat.
  uint32_t stamp = now.unixtime() / 60U;

  if (!setting && !ringing && now.hour() == alarmH && now.minute() == alarmM && stamp != lastAlarmMinute) {
    lastAlarmMinute = stamp;
    startAlarm(now);
  }

  // Dieu khien relay theo thu va gio RTC.
  serviceRelay(now);
  // Cap nhat buzzer.
  updateBuzzer();
  // Cap nhat LCD moi 250 ms.
  static uint32_t lastLCD = 0;
  if (millis() - lastLCD >= 250U) {
    lastLCD = millis();
    drawLCD(now);
  }
  delay(5);
}