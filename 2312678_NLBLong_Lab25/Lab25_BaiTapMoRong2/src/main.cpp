/*
 * Lab 25 - BTMR2: Dong bo RTC DS1307 bang NTP
 * ESP32-S3 + DS1307 + LCD1602 + Buzzer + NVS
 *
 * I2C: SDA=41, SCL=40
 * Buzzer=18, SET=4, +H=5, +M=6
 * WiFi: Wokwi-GUEST
 * Mui gio: Viet Nam (UTC+7)
 */

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <time.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

#define BUZZER_PIN 18
#define BUZZER_CHANNEL 4
#define BTN_SET 4
#define BTN_H 5
#define BTN_M 6

const char *WIFI_SSID = "Wokwi-GUEST";
const int UTC_OFFSET_SECONDS = 7 * 3600;

RTC_DS1307 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences prefs;

const uint8_t buttonPins[] = {BTN_SET, BTN_H, BTN_M};
const char *DOW[] = {"CN", "T2", "T3", "T4", "T5", "T6", "T7"};

uint8_t alarmH = 6;
uint8_t alarmM = 30;

bool setting = false;
bool ringing = false;
bool ntpSynced = false;
bool ntpConfigured = false;

uint32_t lastAlarmMinute = 0;
uint32_t lastWiFiTry = 0;
uint32_t lastNtpTry = 0;
uint32_t lastNtpSync = 0;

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

// Dieu khien buzzer bang PWM.
// Khong dung tone() va noTone().
void updateBuzzer() {
  uint8_t duty =
      (ringing && (millis() / 250U) % 2U == 0U)
          ? 128
          : 0;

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
    Serial.printf("[NVS] Da luu bao thuc %02u:%02u\n", alarmH, alarmM);
  } else {
    Serial.println("[NVS] Khong mo duoc bo nho");
  }
}

// Bat chuong bao thuc.
void startAlarm(const DateTime &now) {
  ringing = true;
  setting = false;

  Serial.printf(
    "[ALARM] GIO HEN - %04u-%02u-%02u %02u:%02u:%02u\n",
    now.year(), now.month(), now.day(),
    now.hour(), now.minute(), now.second()
  );
}

// Ket noi WiFi va dong bo DS1307 qua NTP.
void serviceNTP() {
  uint32_t ms = millis();

  // Ket noi lai WiFi sau moi 15 giay neu mat mang.
  if (WiFi.status() != WL_CONNECTED) {
    if (lastWiFiTry == 0 || ms - lastWiFiTry >= 15000UL) {
      lastWiFiTry = ms;
      Serial.println("[WiFi] Ket noi Wokwi-GUEST...");
      WiFi.begin(WIFI_SSID, "", 6);
    }
    ntpConfigured = false;
    return;
  }

  // Cau hinh NTP khi WiFi da ket noi.
  if (!ntpConfigured) {
    Serial.printf( "[WiFi] OK IP=%s\n", WiFi.localIP().toString().c_str());
    configTime( UTC_OFFSET_SECONDS, 0, "pool.ntp.org", "time.google.com");
    ntpConfigured = true;
    lastNtpTry = 0;
  }

  // Dong bo lai moi 1 gio.
  if (ntpSynced &&  ms - lastNtpSync < 3600000UL) return;
  // Khong thu NTP qua lien tuc.
  if (lastNtpTry != 0 && ms - lastNtpTry < 2000UL) return;
  
  lastNtpTry = ms;
  struct tm tmNow;
  // Doc gio mang va kiem tra nam hop le.
  if (getLocalTime(&tmNow, 100) && tmNow.tm_year + 1900 >= 2024) {
    // Ghi gio NTP vao DS1307.
    rtc.adjust(DateTime( tmNow.tm_year + 1900, tmNow.tm_mon + 1, tmNow.tm_mday,
        tmNow.tm_hour, tmNow.tm_min, tmNow.tm_sec)
    );

    ntpSynced = true;
    lastNtpSync = ms;

    Serial.printf( "[NTP] Dong bo DS1307 OK: " "%04d-%02d-%02d %02d:%02d:%02d (UTC+7)\n",
      tmNow.tm_year + 1900, tmNow.tm_mon + 1, tmNow.tm_mday,
      tmNow.tm_hour, tmNow.tm_min, tmNow.tm_sec);

  } else {
    Serial.println("[NTP] Chua nhan duoc thoi gian, tiep tuc dung RTC");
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
    snprintf(row1, sizeof(row1), "%02u:%02u:%02u",
      now.hour(), now.minute(), now.second() );

  } else {
    snprintf(row0, sizeof(row0), "%s %02u/%02u/%04u",
      DOW[now.dayOfTheWeek()], now.day(), now.month(), now.year()
    );

    // N: Da dong bo NTP.
    // -: Chua dong bo NTP.
    snprintf(row1, sizeof(row1), "%02u:%02u:%02u A%02u:%02u %c",
      now.hour(), now.minute(), now.second(),
      alarmH, alarmM, ntpSynced ? 'N' : '-');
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

  // Khoi tao PWM cho buzzer.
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

  // Chua co du lieu: hen bao thuc vao phut sau.
  if (!saved || alarmH > 23 || alarmM > 59) {
    DateTime next(rtc.now().unixtime() + 60U);

    alarmH = next.hour();
    alarmM = next.minute();
  }

  Serial.printf("[RTC] OK, gio bao thuc %02u:%02u\n", alarmH, alarmM);

  // Bat WiFi de dong bo NTP.
  WiFi.mode(WIFI_STA);

  Serial.println( "[BTMR2] Bat dau dong bo NTP UTC+7");
  Serial.println( "[BTMR2] Mat WiFi van su dung RTC");
}

void loop() {
  // Thu dong bo NTP, khong chan RTC khi mat WiFi.
  serviceNTP();
  DateTime now = rtc.now();
  bool keySet = pressed(0);
  bool keyH = pressed(1);
  bool keyM = pressed(2);

  // SET: Vao/lưu cai dat hoac huy chuong.
  if (keySet) {
    if (ringing) {
      ringing = false;
      Serial.println("[ALARM] Da huy bang SET");

    } else {
      setting = !setting;
      if (!setting) saveAlarm();

      Serial.println( setting ? "[SET] Vao cai dat"  : "[SET] Luu va thoat" );
    }
  }

  // +H: Tang gio khi cai dat.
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

  // Kiem tra gio bao thuc.
  uint32_t stamp = now.unixtime() / 60U;

  if (!setting && !ringing &&  now.hour() == alarmH &&  now.minute() == alarmM &&
      stamp != lastAlarmMinute) {
    lastAlarmMinute = stamp;
    startAlarm(now);
  }

  updateBuzzer();

  // Cap nhat LCD moi 250 ms.
  static uint32_t lastLCD = 0;
  if (millis() - lastLCD >= 250U) {
    lastLCD = millis();
    drawLCD(now);
  }

  delay(5);
}