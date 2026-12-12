/*
 * LAB 33 - Bài tập mở rộng 1: Lưu băm SHA-256.
 * mbedtls; chuyển NVS cũ sang hash, xoá bản rõ sau khi lưu thành công.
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

#include <mbedtls/sha256.h>
uint8_t passwordHash[32] = {};
bool hashPin(const String& pin, uint8_t result[32]) {
  return mbedtls_sha256_ret(reinterpret_cast<const uint8_t*>(pin.c_str()), pin.length(), result, 0) == 0;
}
bool loadPassword() {
  if (!prefs.begin("door", false)) return false;
  if (prefs.isKey("sha256")) {
    if (prefs.getBytesLength("sha256") != sizeof(passwordHash) ||
        prefs.getBytes("sha256", passwordHash, sizeof(passwordHash)) != sizeof(passwordHash)) return false;
  } else {
    // Chuyển PIN cũ sang hash; chỉ xoá bản rõ sau khi ghi hash thành công.
    String legacy = prefs.getString("pass", "1234");
    uint8_t digest[32];
    if (!validPin(legacy) || !hashPin(legacy, digest)) return false;
    if (prefs.putBytes("sha256", digest, sizeof(digest)) != sizeof(digest)) return false;
    memcpy(passwordHash, digest, sizeof(digest));
  }
  if (prefs.isKey("pass") && !prefs.remove("pass")) return false;
  return true;
}
bool checkPassword(const String& candidate) {
  uint8_t digest[32];
  if (!validPin(candidate) || !hashPin(candidate, digest)) return false;
  uint8_t difference = 0;
  for (size_t i = 0; i < sizeof(digest); ++i) difference |= digest[i] ^ passwordHash[i];
  return difference == 0;
}
bool savePassword(const String& candidate) {
  uint8_t digest[32];
  if (!validPin(candidate) || !hashPin(candidate, digest)) return false;
  if (prefs.putBytes("sha256", digest, sizeof(digest)) != sizeof(digest)) return false;
  memcpy(passwordHash, digest, sizeof(digest)); return true;
}
void onDoorOpened(const char*) {}
void setup() { setupDoor(); }
void loop() {
  if (!ready) return;
  updateTimers(); handleKey(keypad.getKey());
  if (dirty) draw();
}
