
/*
 * Lab 25 - BTMR1: Bao thuc Snooze 5 phut
 * ESP32-S3 + DS1307 + LCD1602 + Buzzer + NVS
 * I2C: SDA=41, SCL=40
 * Buzzer=18, SET=4, +H=5, +M=6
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

const uint32_t SNOOZE_SECONDS = 300; // 5 phut

RTC_DS1307 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences prefs;

const uint8_t buttonPins[] = {BTN_SET, BTN_H, BTN_M};
const char *DOW[] = {"CN", "T2", "T3", "T4", "T5", "T6", "T7"};

uint8_t alarmH = 6;
uint8_t alarmM = 30;

bool setting = false;
bool ringing = false;
bool snoozePending = false;

uint32_t snoozeDueEpoch = 0;
uint32_t lastAlarmMinute = 0;
uint8_t previousDuty = 255;

// Hien thi du 16 ky tu, xoa phan du tren LCD.
void printRow(uint8_t row, const char *text) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16.16s", text);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

// Chong doi phim 45 ms, nhan mot lan/lan bam.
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

// Dieu khien coi bang PWM, khong dung tone()/noTone().
void updateBuzzer() {
  uint8_t duty = (ringing && (millis() / 250) % 2 == 0) ? 128 : 0;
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
    Serial.printf("[NVS] Da luu %02d:%02d\n", alarmH, alarmM);
  } else {
    Serial.println("[NVS] Khong mo duoc bo nho");
  }
}

// Bat chuong bao thuc.
void startAlarm(const DateTime &now, const char *reason) {
  ringing = true;
  setting = false;

  Serial.printf("[ALARM] %s - %04d-%02d-%02d %02d:%02d:%02d\n",
    reason, now.year(), now.month(), now.day(),
    now.hour(), now.minute(), now.second()
  );
}

// Cap nhat noi dung LCD.
void drawLCD(const DateTime &now) {
  char row0[25], row1[25];

  if (setting) {
    snprintf(row0, sizeof(row0), "DAT GIO BAO THUC");
    snprintf(row1, sizeof(row1), "%02d:%02d SET=LUU", alarmH, alarmM);

  } else if (ringing) {
    snprintf(row0, sizeof(row0), "BAO THUC! +H:5P");
    snprintf(row1, sizeof(row1), "%02d:%02d:%02d", now.hour(), now.minute(), now.second());

  } else if (snoozePending) {
    DateTime next(snoozeDueEpoch);
    snprintf(row0, sizeof(row0), "SNOOZE 5 PHUT");
    snprintf(row1, sizeof(row1), "NHAC %02d:%02d:%02d", next.hour(), next.minute(), next.second());

  } else {
    snprintf(row0, sizeof(row0), "%s %02d/%02d/%04d",
             DOW[now.dayOfTheWeek()], now.day(), now.month(), now.year());

    snprintf(row1, sizeof(row1), "%02d:%02d:%02d A%02d:%02d",
             now.hour(), now.minute(), now.second(), alarmH, alarmM);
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

  // Khoi tao LCD va RTC.
  Wire.begin(41, 40);
  lcd.init();
  lcd.backlight();

  if (!rtc.begin(&Wire)) {
    printRow(0, "LOI RTC DS1307");
    Serial.println("[RTC] Khong tim thay DS1307");
    while (true) delay(1000);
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

  // Neu chua co NVS, dat bao thuc vao phut sau.
  if (!saved || alarmH > 23 || alarmM > 59) {
    DateTime next(rtc.now().unixtime() + 60);
    alarmH = next.hour();
    alarmM = next.minute();
  }

  Serial.printf("[RTC] OK, bao thuc %02d:%02d\n", alarmH, alarmM);
  Serial.println("[BTMR1] +H: Snooze 5 phut");
  Serial.println("[BTMR1] +M: Tat chuong | SET: Huy");
}

void loop() {
  DateTime now = rtc.now();
  bool keySet = pressed(0);
  bool keyH = pressed(1);
  bool keyM = pressed(2);

  // SET: Chinh/lưu gio hoac huy bao thuc.
  if (keySet) {
    if (ringing || snoozePending) {
      ringing = false;
      snoozePending = false;
      Serial.println("[ALARM] Da huy bang SET");
    } else {
      setting = !setting;
      if (!setting) saveAlarm();
      
      Serial.println(setting ? "[SET] Vao cai dat" : "[SET] Luu va thoat");
    }
  }

  // +H: Tang gio hoac Snooze 5 phut.
  if (keyH) {
    if (ringing) {
      ringing = false;
      snoozePending = true;
      snoozeDueEpoch = now.unixtime() + SNOOZE_SECONDS;

      DateTime next(snoozeDueEpoch);
      Serial.printf( "[SNOOZE] Hen bao lai luc %02d:%02d:%02d\n", next.hour(), next.minute(), next.second() );
    } else if (setting) {
      alarmH = (alarmH + 1) % 24;
    }
  }

  // +M: Tang phut hoac tat chuong.
  if (keyM) {
    if (ringing) {
      ringing = false;
      snoozePending = false;
      Serial.println("[ALARM] Da tat bang +M");

    } else if (setting) {
      alarmM = (alarmM + 1) % 60;
    }
  }

  // Kiem tra bao thuc theo gio da cai dat.
  uint32_t stamp = now.unixtime() / 60;

  if (!setting && !ringing && !snoozePending &&
      now.hour() == alarmH && now.minute() == alarmM &&  stamp != lastAlarmMinute) {
    lastAlarmMinute = stamp;
    startAlarm(now, "GIO HEN");
  }

  // Bao lai sau dung 5 phut.
  if (!setting && snoozePending && now.unixtime() >= snoozeDueEpoch) {
    snoozePending = false;
    startAlarm(now, "SNOOZE 5 PHUT");
  }

  updateBuzzer();
  // Cap nhat LCD moi 250 ms.
  static uint32_t lastLCD = 0;
  if (millis() - lastLCD >= 250) {
    lastLCD = millis();
    drawLCD(now);
  }
  delay(5);
}