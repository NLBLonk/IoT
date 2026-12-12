/*
 * LAB 33 - Khoá cửa mật khẩu: Keypad 4x4 + LCD + servo chốt cửa
 * Keypad R1..R4 = GPIO 4,5,6,7 ; C1..C4 = GPIO 15,16,17,18 | Servo GPIO38 | Buzzer GPIO21
 * Mật khẩu mặc định 1234, lưu bằng Preferences. Phím:
 *   # = xác nhận, * = xoá, A = đổi mật khẩu (nhập mật khẩu cũ trước), D = khoá ngay
 * Sai 3 lần -> khoá bàn phím 30 s.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

#define SERVO_PIN 38
#define BUZZER 21
const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = { {'1','2','3','A'}, {'4','5','6','B'}, {'7','8','9','C'}, {'*','0','#','D'} };
byte rowPins[ROWS] = {4, 5, 6, 7};
byte colPins[COLS] = {15, 16, 17, 18};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences prefs;

String password, input;
//enum Mode { LOCKED, UNLOCKED, VERIFY_OLD, NEW_PASS, LOCKOUT } mode = LOCKED;

enum Mode {
  LOCKED,
  UNLOCKED,
  VERIFY_OLD,
  NEW_PASS,
  LOCKOUT
};

Mode mode = Mode::LOCKED;

int wrong = 0; unsigned long modeT = 0;

//void servoAngle(int a) { ledcWrite(0, (uint32_t)map(a, 0, 180, 500, 2400) * 65535 / 20000); }

void servoAngle(int a) {
  uint32_t pulseUs = map(a, 0, 180, 500, 2400);
  ledcWrite(2, pulseUs * 16383UL / 20000UL);
}

void beep(int f, int ms) { tone(BUZZER, f, ms); }

void show(const char* l0) {
  lcd.clear(); lcd.print(l0);
  lcd.setCursor(0, 1);
  for (unsigned i = 0; i < input.length(); i++) lcd.print('*');
}
void setMode(Mode m) {
  mode = m; modeT = millis(); input = "";
  switch (m) {
    case LOCKED:     servoAngle(0);  show("Nhap mat khau:"); break;
    case UNLOCKED:   servoAngle(90); show("CUA DA MO  (D)"); break;
    case VERIFY_OLD: show("Mat khau cu:"); break;
    case NEW_PASS:   show("Mat khau moi:"); break;
    case LOCKOUT:    show("Sai 3 lan! Doi"); break;
  }
}

void setup() {
  Serial.begin(115200);
  ledcSetup(2, 50, 14); ledcAttachPin(SERVO_PIN, 2);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  prefs.begin("door", true); password = prefs.getString("pass", "1234"); prefs.end();
  setMode(LOCKED);
}

void loop() {
  if (mode == LOCKOUT) {
    unsigned long left = 30 - (millis() - modeT) / 1000;
    lcd.setCursor(0, 1); lcd.printf("%2lu s            ", left);
    if (millis() - modeT > 30000) { wrong = 0; setMode(LOCKED); }
    return;
  }
  if (mode == UNLOCKED && millis() - modeT > 10000) setMode(LOCKED);   // tự khoá sau 10 s

  char k = keypad.getKey();
  if (!k) return;
  beep(1500, 30);
  if (k == 'D') { setMode(LOCKED); return; }
  if (k == 'A' && mode == LOCKED) { setMode(VERIFY_OLD); return; }
  if (k == '*') { input = ""; show(mode == NEW_PASS ? "Mat khau moi:" : mode == VERIFY_OLD ? "Mat khau cu:" : "Nhap mat khau:"); return; }
  if (k >= '0' && k <= '9') { if (input.length() < 8) input += k; lcd.setCursor(input.length() - 1, 1); lcd.print('*'); return; }
  if (k != '#') return;

  if (mode == LOCKED || mode == VERIFY_OLD) {
    if (input == password) {
      wrong = 0; beep(2500, 150);
      setMode(mode == LOCKED ? UNLOCKED : NEW_PASS);
    } else {
      wrong++; beep(300, 500);
      Serial.printf("Sai mat khau (%d/3)\n", wrong);
      if (wrong >= 3) setMode(LOCKOUT); else setMode(LOCKED);
    }
  } else if (mode == NEW_PASS) {
    if (input.length() < 4) { show("Toi thieu 4 so!"); delay(1000); setMode(NEW_PASS); return; }
    password = input;
    prefs.begin("door", false); prefs.putString("pass", password); prefs.end();
    lcd.clear(); lcd.print("Da doi mat khau"); delay(1200);
    setMode(LOCKED);
  }
}
