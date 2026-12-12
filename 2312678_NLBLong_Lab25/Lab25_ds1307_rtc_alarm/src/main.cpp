/*
 * LAB 25 - Đồng hồ thời gian thực DS1307 + báo thức
 * DS1307 (0x68) + LCD1602 (0x27) chung I2C. Buzzer GPIO18.
 * BTN1 GPIO4: vào/ra chế độ đặt báo thức | BTN2 GPIO5: +1 giờ | BTN3 GPIO6: +1 phút / tắt chuông
 */
#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

#define BUZZER 18
const int BTN[3] = {4, 5, 6};
RTC_DS1307 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences prefs;

uint8_t alarmH = 6, alarmM = 30;
bool setting = false, ringing = false;
int lastRingMinute = -1;
const char* DOW[] = {"CN", "T2", "T3", "T4", "T5", "T6", "T7"};

bool pressed(int i) {
  static int last[3] = {HIGH, HIGH, HIGH}; static unsigned long t[3];
  int r = digitalRead(BTN[i]);
  if (r != last[i] && millis() - t[i] > 40) { t[i] = millis(); last[i] = r; return r == LOW; }
  return false;
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) pinMode(BTN[i], INPUT_PULLUP);
  Wire.begin(41, 40);
  lcd.init(); lcd.backlight();
  if (!rtc.begin(&Wire)) { lcd.print("Khong thay RTC"); while (true) delay(1000); }
  if (!rtc.isrunning()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));  // đặt giờ theo lúc biên dịch
  prefs.begin("alarm", true); alarmH = prefs.getUChar("h", 6); alarmM = prefs.getUChar("m", 30); prefs.end();
}

void loop() {
  DateTime now = rtc.now();
  if (pressed(0)) {
    setting = !setting; lcd.clear();
    if (!setting) { prefs.begin("alarm", false); prefs.putUChar("h", alarmH); prefs.putUChar("m", alarmM); prefs.end(); }
  }
  if (pressed(1) && setting) alarmH = (alarmH + 1) % 24;
  if (pressed(2)) {
    if (ringing) { ringing = false; noTone(BUZZER); }
    else if (setting) alarmM = (alarmM + 1) % 60;
  }

  // Kích hoạt báo thức đúng một lần mỗi phút trùng
  if (!setting && now.hour() == alarmH && now.minute() == alarmM && lastRingMinute != now.minute()) {
    ringing = true; lastRingMinute = now.minute();
    Serial.println("BAO THUC!");
  }
  if (now.minute() != alarmM) lastRingMinute = -1;
  if (ringing) { if ((millis() / 200) % 2) tone(BUZZER, 2500); else noTone(BUZZER); }

  static unsigned long t = 0;
  if (millis() - t < 250) return;
  t = millis();
  if (setting) {
    lcd.setCursor(0, 0); lcd.print("DAT BAO THUC    ");
    lcd.setCursor(0, 1); lcd.printf("   %02u:%02u  (+H +M)", alarmH, alarmM);
  } else {
    lcd.setCursor(0, 0); lcd.printf("%s %02d/%02d/%04d  ", DOW[now.dayOfTheWeek()], now.day(), now.month(), now.year());
    lcd.setCursor(0, 1); lcd.printf("%02d:%02d:%02d  A%02u:%02u", now.hour(), now.minute(), now.second(), alarmH, alarmM);
  }
}
