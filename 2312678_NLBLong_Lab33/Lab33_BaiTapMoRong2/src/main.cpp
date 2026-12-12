/*
 * LAB 33 - Bài tập mở rộng 2: Nhật ký mở cửa có thời gian.
 * DS1307 I2C chung GPIO41/40; SD CS/SCK/DO/DI: GPIO10/12/13/11.
 * Keypad R:4/5/6/7, C:15/16/17/18; LCD SDA/SCL:41/40.
 * Servo GPIO38 (50 Hz, 14 bit), buzzer GPIO21, timer riêng.
 * # xác nhận, * xoá, A đổi PIN, D khoá ngay; sai 3 lần chờ 30 s.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

constexpr int SERVO_PIN = 38, BUZZER = 21, SERVO_CH = 0, BUZZER_CH = 6;
constexpr uint32_t OPEN_MS = 10000, LOCKOUT_MS = 30000;
const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {{'1','2','3','A'},{'4','5','6','B'},{'7','8','9','C'},{'*','0','#','D'}};
byte rowPins[ROWS] = {4,5,6,7}, colPins[COLS] = {15,16,17,18};
Keypad keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences prefs;
enum Mode { LOCKED, UNLOCKED, VERIFY_OLD, NEW_PASS, LOCKOUT };
Mode mode = LOCKED;
char input[9] = {};
size_t inputLength = 0;
uint8_t wrong = 0;
uint32_t modeSince = 0, beepSince = 0, beepDuration = 0, noticeSince = 0;
bool ready = false, dirty = true, beepActive = false;
const char* notice = nullptr;
int lastSecond = -1;

bool validPin(const String& pin) {
  if (pin.length() < 4 || pin.length() > 8) return false;
  for (size_t i = 0; i < pin.length(); ++i) if (pin[i] < '0' || pin[i] > '9') return false;
  return true;
}

uint32_t servoDuty(int angle) {
  angle = constrain(angle, 0, 180);
  uint32_t pulse = 500 + uint32_t(angle) * 1900 / 180;
  return (pulse * 16383 + 10000) / 20000;
}
void servoAngle(int angle) { ledcWrite(SERVO_CH, servoDuty(angle)); }
void beep(int frequency, uint32_t duration) {
  ledcWriteTone(BUZZER_CH, frequency);
  beepSince = millis(); beepDuration = duration; beepActive = true;
}
void clearInput() { memset(input, 0, sizeof(input)); inputLength = 0; dirty = true; }
void setNotice(const char* text) { notice = text; noticeSince = millis(); dirty = true; }

void printLine(int row, const char* text) {
  char line[17]; snprintf(line, sizeof(line), "%-16.16s", text);
  lcd.setCursor(0, row); lcd.print(line);
}
const char* modeName() {
  switch (mode) {
    case LOCKED: return "LOCKED";
    case UNLOCKED: return "UNLOCKED";
    case VERIFY_OLD: return "VERIFY_OLD";
    case NEW_PASS: return "NEW_PASS";
    default: return "LOCKOUT";
  }
}
uint32_t secondsRemaining(uint32_t now) {
  uint32_t duration = mode == LOCKOUT ? LOCKOUT_MS : (mode == UNLOCKED ? OPEN_MS : 0);
  uint32_t elapsed = uint32_t(now - modeSince);
  return duration == 0 || elapsed >= duration ? 0 : (duration - elapsed + 999) / 1000;
}
void draw() {
  const char* title = "Nhap mat khau:";
  if (mode == UNLOCKED) title = "CUA DA MO (D)";
  else if (mode == VERIFY_OLD) title = "Mat khau cu:";
  else if (mode == NEW_PASS) title = "Mat khau moi:";
  else if (mode == LOCKOUT) title = "Sai 3 lan! Doi";
  printLine(0, notice ? notice : title);
  char line[17] = {};
  if (mode == LOCKOUT || mode == UNLOCKED) {
    snprintf(line, sizeof(line), "Con %lu s", (unsigned long)secondsRemaining(millis()));
  } else {
    memset(line, '*', inputLength); line[inputLength] = '\0';
  }
  printLine(1, line); dirty = false;
}
void setMode(Mode next) {
  mode = next; modeSince = millis(); lastSecond = -1; notice = nullptr; clearInput();
  if (next == UNLOCKED) servoAngle(90);
  else servoAngle(0);
}
void failedAttempt() {
  ++wrong; beep(300, 500);
  Serial.printf("Sai mat khau (%u/3)\n", unsigned(wrong));
  setMode(wrong >= 3 ? LOCKOUT : LOCKED);
  if (mode != LOCKOUT) setNotice("Sai mat khau!");
}

bool loadPassword();
bool checkPassword(const String& candidate);
bool savePassword(const String& candidate);
void onDoorOpened(const char* source);

enum OpenResult { OPENED, BAD_PASSWORD, BLOCKED, MODE_BUSY, STORAGE_ERROR };
OpenResult tryUnlock(const String& candidate, const char* source) {
  if (!ready) return STORAGE_ERROR;
  if (mode == LOCKOUT) return BLOCKED;
  if (mode != LOCKED) return MODE_BUSY;  // Không kéo dài thời gian mở hoặc bỏ qua bước đổi PIN.
  if (!checkPassword(candidate)) { failedAttempt(); return BAD_PASSWORD; }
  wrong = 0; setMode(UNLOCKED); beep(2500, 150);
  onDoorOpened(source);
  Serial.printf("Mo cua: %s\n", source);
  return OPENED;
}

void handleKey(char key) {
  if (!ready || mode == LOCKOUT || !key) return;
  beep(1500, 30);
  if (key == 'D') { setMode(LOCKED); return; }
  if (mode == UNLOCKED) return;
  if (key == 'A' && mode == LOCKED) { setMode(VERIFY_OLD); return; }
  if (key == '*') { clearInput(); notice = nullptr; return; }
  if (key >= '0' && key <= '9') {
    if (inputLength < 8) { input[inputLength++] = key; input[inputLength] = '\0'; dirty = true; notice = nullptr; }
    else setNotice("Toi da 8 so!");
    return;
  }
  if (key != '#') return;
  String candidate(input);
  if (mode == LOCKED) { tryUnlock(candidate, "KEYPAD"); return; }
  if (mode == VERIFY_OLD) {
    if (checkPassword(candidate)) { wrong = 0; setMode(NEW_PASS); }
    else failedAttempt();
    return;
  }
  if (mode == NEW_PASS) {
    if (!validPin(candidate)) { clearInput(); setNotice("Can 4-8 chu so!"); return; }
    if (!savePassword(candidate)) { clearInput(); setNotice("Loi luu NVS!"); return; }
    setMode(LOCKED); setNotice("Da doi mat khau"); beep(2500, 150);
  }
}

void updateTimers() {
  uint32_t now = millis();
  if (beepActive && uint32_t(now - beepSince) >= beepDuration) {
    ledcWrite(BUZZER_CH, 0); beepActive = false;
  }
  if (mode == UNLOCKED && uint32_t(now - modeSince) >= OPEN_MS) setMode(LOCKED);
  if (mode == LOCKOUT && uint32_t(now - modeSince) >= LOCKOUT_MS) { wrong = 0; setMode(LOCKED); }
  if (notice && uint32_t(now - noticeSince) >= 1200) { notice = nullptr; dirty = true; }
  int second = secondsRemaining(now);
  if (second != lastSecond) { lastSecond = second; dirty = true; }
}

bool setupDoor() {
  Serial.begin(115200);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  // ESP32-S3 hỗ trợ tối đa 14 bit. Buzzer ở timer khác, không dùng tone() kênh 0.
  bool servoOk = ledcSetup(SERVO_CH, 50, 14) > 0;
  bool buzzerOk = ledcSetup(BUZZER_CH, 1500, 10) > 0;
  if (!servoOk || !buzzerOk) {
    printLine(0, "PWM ERROR"); printLine(1, "Kiem tra Serial");
    Serial.println("Loi khoi tao PWM!"); return false;
  }
  ledcAttachPin(SERVO_PIN, SERVO_CH); ledcAttachPin(BUZZER, BUZZER_CH);
  servoAngle(0); ledcWrite(BUZZER_CH, 0);
  if (!loadPassword()) {
    printLine(0, "Loi NVS/hash!"); printLine(1, "Cua giu khoa");
    Serial.println("Khong tai duoc mat khau; cua giu khoa."); return false;
  }
  ready = true; setMode(LOCKED); draw(); return true;
}

String password;
bool loadPassword() {
  if (!prefs.begin("door", false)) return false;
  password = prefs.getString("pass", "1234");
  return validPin(password);
}
bool checkPassword(const String& candidate) { return validPin(candidate) && candidate == password; }
bool savePassword(const String& candidate) {
  if (!validPin(candidate) || prefs.putString("pass", candidate) != candidate.length()) return false;
  password = candidate; return true;
}

#include <RTClib.h>
#include <SPI.h>
#include <SD.h>
RTC_DS1307 rtc;
constexpr int SD_CS = 10, SD_SCK = 12, SD_MISO = 13, SD_MOSI = 11;
bool rtcReady = false, sdReady = false;
bool logOpening(const char* source) {
  if (!rtcReady || !sdReady || !rtc.isrunning()) {
    Serial.println("Khong ghi log: RTC/SD chua san sang."); return false;
  }
  DateTime time = rtc.now();
  if (!time.isValid()) { Serial.println("Khong ghi log: thoi gian RTC khong hop le."); return false; }
  char line[96];
  int length = snprintf(line, sizeof(line), "%04u-%02u-%02uT%02u:%02u:%02u,OPEN,%s\n",
      unsigned(time.year()), unsigned(time.month()), unsigned(time.day()),
      unsigned(time.hour()), unsigned(time.minute()), unsigned(time.second()), source);
  if (length <= 0 || size_t(length) >= sizeof(line)) return false;
  File file = SD.open("/door.csv", FILE_APPEND);
  if (!file) { Serial.println("Khong mo duoc door.csv."); return false; }
  bool ok = true;
  if (file.size() == 0) {
    const char* header = "rtc_time,event,source\n";
    ok = file.print(header) == strlen(header);
  }
  if (ok) ok = file.print(line) == size_t(length);
  file.flush(); ok = ok && file.getWriteError() == 0; file.close();
  if (ok) Serial.printf("LOG: %s", line);
  else Serial.println("Loi ghi nhat ky SD.");
  return ok;
}
void setupLogger() {
  rtcReady = rtc.begin(&Wire) && rtc.isrunning();
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  sdReady = SD.begin(SD_CS, SPI, 4000000);
  if (!rtcReady) Serial.println("RTC loi/dung: kiem tra initTime, khong tu tao moc thoi gian.");
  if (!sdReady) Serial.println("Khong khoi tao duoc SD.");
}
void onDoorOpened(const char* source) { if (!logOpening(source)) setNotice("Mo cua: LOI LOG"); }
void setup() { if (setupDoor()) setupLogger(); }
void loop() {
  if (!ready) return;
  updateTimers(); handleKey(keypad.getKey());
  if (dirty) draw();
}
