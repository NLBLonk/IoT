/*
 * LAB 33 - Bài tập mở rộng 3: Mở cửa từ xa qua web
 * Board: ESP32-S3-DevKitC-1.
 * LCD SDA/SCL: GPIO41/40; keypad R:4/5/6/7, C:15/16/17/18.
 * Servo GPIO38: 50 Hz, 14 bit; buzzer GPIO21 dùng timer riêng.
 * PIN mặc định 1234; # xác nhận, * xóa, A đổi PIN, D khóa ngay.
 * Tự khóa sau 10 s; sai 3 lần qua keypad/web thì khóa nhập 30 s.
 * Web: http://localhost:8180/ — server khởi động sau khi WiFi kết nối.
 * Không dùng delay().
 */

#include <Arduino.h>
#include <Wire.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>

constexpr int SERVO_PIN = 38, BUZZER_PIN = 21; 
constexpr int SERVO_CH = 0, BUZZER_CH = 6;
constexpr uint32_t OPEN_MS = 10000, LOCKOUT_MS = 30000;

const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'}, {'4','5','6','B'},
  {'7','8','9','C'}, {'*','0','#','D'}
};
byte rowPins[ROWS] = {4,5,6,7}, colPins[COLS] = {15,16,17,18};

Keypad keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences prefs;
WebServer server(80);

enum Mode { LOCKED, UNLOCKED, VERIFY_OLD, NEW_PASS, LOCKOUT };
Mode mode = Mode::LOCKED;
enum OpenResult { OPENED, BAD_PASSWORD, BLOCKED, MODE_BUSY, STORAGE_ERROR };

String password;
char input[9] = {};
size_t inputLength = 0;
uint8_t wrong = 0;

uint32_t modeSince = 0, beepSince = 0, beepDuration = 0;
uint32_t noticeSince = 0, wifiAttemptMs = 0;
bool ready = false, dirty = true, beepActive = false;
bool wifiWasConnected = false, webStarted = false;
const char* notice = nullptr;
int lastSecond = -1;

// ---------- Mật khẩu và Preferences ----------

bool validPin(const String& pin) {
  if (pin.length() < 4 || pin.length() > 8) return false;
  for (size_t i = 0; i < pin.length(); ++i) {
    if (pin[i] < '0' || pin[i] > '9') return false;
  }
  return true;
}

bool loadPassword() {
  if (!prefs.begin("door", false)) return false;
  password = prefs.isKey("pass") ? prefs.getString("pass", "") : "1234";
  return validPin(password);
}

bool checkPassword(const String& candidate) {
  return validPin(candidate) && candidate == password;
}

bool savePassword(const String& candidate) {
  if (!validPin(candidate)) return false;
  if (prefs.putString("pass", candidate) != candidate.length()) return false;
  password = candidate;
  return true;
}

// ---------- Servo và buzzer ----------

void servoAngle(int angle) {
  angle = constrain(angle, 0, 180);
  uint32_t pulseUs = 500 + uint32_t(angle) * 1900 / 180;
  ledcWrite(SERVO_CH, (pulseUs * 16383UL + 10000UL) / 20000UL);
}

void beep(int frequency, uint32_t duration) {
  ledcWriteTone(BUZZER_CH, frequency);
  beepSince = millis(); beepDuration = duration; beepActive = true;
}

// ---------- LCD ----------

void printLine(int row, const char* text) {
  char line[17];
  snprintf(line, sizeof(line), "%-16.16s", text);
  lcd.setCursor(0, row); lcd.print(line);
}

void clearInput() {
  memset(input, 0, sizeof(input));
  inputLength = 0; dirty = true;
}

void setNotice(const char* text) {
  notice = text; noticeSince = millis(); dirty = true;
}

const char* modeName() {
  switch (mode) {
    case LOCKED:     return "LOCKED";
    case UNLOCKED:   return "UNLOCKED";
    case VERIFY_OLD: return "VERIFY_OLD";
    case NEW_PASS:   return "NEW_PASS";
    case LOCKOUT:    return "LOCKOUT";
    default:         return "UNKNOWN";
  }
}

uint32_t secondsRemaining(uint32_t now) {
  uint32_t duration = mode == LOCKOUT ? LOCKOUT_MS : (mode == UNLOCKED ? OPEN_MS : 0);
  uint32_t elapsed = now - modeSince;
  if (!duration || elapsed >= duration) return 0;
  return (duration - elapsed + 999) / 1000;
}

void draw() {
  const char* title = "Nhap mat khau:";
  switch (mode) {
    case UNLOCKED:   title = "CUA DA MO (D)";  break;
    case VERIFY_OLD: title = "Mat khau cu:";   break;
    case NEW_PASS:   title = "Mat khau moi:";  break;
    case LOCKOUT:    title = "Sai 3 lan! Doi"; break;
    default: break;
  }
  printLine(0, notice ? notice : title);

  char line[17] = {};
  if (mode == LOCKOUT || mode == UNLOCKED) {
    snprintf(line, sizeof(line), "Con %lu s", (unsigned long)secondsRemaining(millis()));
  } else {
    memset(line, '*', inputLength);
    line[inputLength] = '\0';
  }
  printLine(1, line); dirty = false;
}

// ---------- Máy trạng thái ----------

void setMode(Mode next) {
  mode = next; modeSince = millis(); lastSecond = -1; notice = nullptr;
  clearInput();
  servoAngle(next == UNLOCKED ? 90 : 0);
}

void failedAttempt() {
  ++wrong; beep(300, 500);
  Serial.printf("Sai mat khau (%u/3)\n", unsigned(wrong));
  setMode(wrong >= 3 ? LOCKOUT : LOCKED);
  if (mode != LOCKOUT) setNotice("Sai mat khau!");
}

OpenResult tryUnlock(const String& candidate, const char* source) {
  if (!ready) return STORAGE_ERROR;
  if (mode == LOCKOUT) return BLOCKED;
  if (mode != LOCKED) return MODE_BUSY;
  if (!checkPassword(candidate)) { failedAttempt(); return BAD_PASSWORD; }

  wrong = 0; setMode(UNLOCKED); beep(2500, 150);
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
    if (inputLength < 8) {
      input[inputLength++] = key; input[inputLength] = '\0';
      dirty = true; notice = nullptr;
    } else {
      setNotice("Toi da 8 so!");
    }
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

  if (beepActive && now - beepSince >= beepDuration) {
    ledcWrite(BUZZER_CH, 0); beepActive = false; }
  if (mode == UNLOCKED && now - modeSince >= OPEN_MS) setMode(LOCKED);
  if (mode == LOCKOUT && now - modeSince >= LOCKOUT_MS) { wrong = 0; setMode(LOCKED); }
  if (notice && now - noticeSince >= 1200) { notice = nullptr; dirty = true; }

  int second = secondsRemaining(now);
  if (second != lastSecond) { lastSecond = second; dirty = true; }
}

// ---------- Giao diện web ----------

const char WEB_PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="vi">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>Lab 33 - Khóa cửa</title>
  <style>
    body { font:18px system-ui; max-width:440px; margin:60px auto; padding:20px; background:#f5f5f5; }
    input,button { box-sizing:border-box; padding:12px; font:inherit; width:100%; margin:8px 0; }
    output { display:block; min-height:48px; }
    small { display:block; color:#555; }
  </style>
</head>
<body>
  <h1>Khóa cửa Lab 33</h1>
  <p id="state" role="status">Đang đọc trạng thái…</p>
  <form id="form">
    <label for="pin">Mật khẩu cửa</label>
    <input id="pin" name="pin" type="password" inputmode="numeric" pattern="[0-9]{4,8}" minlength="4" maxlength="8" autocomplete="off" required>
    <button id="open" disabled>Mở cửa</button>
  </form>
  <output id="message" aria-live="polite"></output>
  <small>Cửa tự khóa sau 10 giây. Sai 3 lần qua keypad hoặc web sẽ khóa nhập 30 giây.</small>
  <script>
    const state = document.getElementById('state');
    const message = document.getElementById('message');
    const button = document.getElementById('open');

    async function refresh() {
      try {
        const response = await fetch('/api/status', {cache:'no-store'});
        const status = await response.json();
        const names = {
          LOCKED:'Cửa đang khóa', UNLOCKED:'Cửa đang mở', LOCKOUT:'Đang khóa nhập',
          VERIFY_OLD:'Đang xác minh mật khẩu cũ', NEW_PASS:'Đang đổi mật khẩu'
        };
        state.textContent = (names[status.mode] || status.mode) + (status.seconds ? ' — còn ' + status.seconds + ' giây' : '');
        button.disabled = !status.ready || status.mode !== 'LOCKED';
      } catch {
        state.textContent = 'Mất kết nối thiết bị';
        button.disabled = true;
      }
    }

    document.getElementById('form').addEventListener('submit', async event => {
      event.preventDefault();
      button.disabled = true;
      try {
        const body = new URLSearchParams(new FormData(event.target));
        const response = await fetch('/unlock', {method:'POST', body:body});
        message.textContent = await response.text();
      } catch {
        message.textContent = 'Không gửi được yêu cầu';
      }
      document.getElementById('pin').value = '';
      await refresh();
    });

    refresh();
    setInterval(refresh, 1000);
  </script>
</body>
</html>
)HTML";

// ---------- HTTP và WiFi ----------

void handleWebUnlock() {
  updateTimers();
  if (!server.hasArg("pin")) {
    server.send(400, "text/plain; charset=utf-8", "Thiếu mật khẩu");
    return; }

  OpenResult result = tryUnlock(server.arg("pin"), "WEB");
  if (result == OPENED) {
    server.send(200, "text/plain; charset=utf-8", "Đã mở cửa trong 10 giây");
  } else if (result == BLOCKED || mode == LOCKOUT) {
    server.send(429, "text/plain; charset=utf-8", "Sai 3 lần. Đợi hết 30 giây rồi thử lại");
  } else if (result == BAD_PASSWORD) {
    server.send(401, "text/plain; charset=utf-8", "Mật khẩu không đúng");
  } else if (result == MODE_BUSY) {
    server.send(409, "text/plain; charset=utf-8", "Cửa đang mở hoặc đang đổi mật khẩu");
  } else {
    server.send(503, "text/plain; charset=utf-8", "Thiết bị chưa sẵn sàng");
  }
}

void setupWeb() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
  });

  server.on("/api/status", HTTP_GET, []() {
    updateTimers();
    char json[128];
    snprintf(json, sizeof(json), "{\"ready\":%s,\"mode\":\"%s\",\"seconds\":%lu}", ready ? "true" : "false", modeName(), (unsigned long)secondsRemaining(millis()));
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
  });

  server.on("/unlock", HTTP_POST, handleWebUnlock);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });

  // Khởi tạo WiFi trước; server được bật khi kết nối thành công.
  WiFi.mode(WIFI_STA);
  WiFi.begin("Wokwi-GUEST", "", 6);
  wifiAttemptMs = millis();
  Serial.println("Dang ket noi Wokwi-GUEST...");
}

void updateWeb() {
  bool connected = WiFi.status() == WL_CONNECTED;

  if (connected && !wifiWasConnected) {
    if (!webStarted) {
      server.begin(); webStarted = true;
      Serial.println("Web server da khoi dong.");
    }
    Serial.printf("WiFi IP: %s | Wokwi VS Code: http://localhost:8180/\n", WiFi.localIP().toString().c_str());
  }

  if (!connected && wifiWasConnected) Serial.println("Mat WiFi, dang ket noi lai...");
  if (!connected && millis() - wifiAttemptMs >= 15000) {
    wifiAttemptMs = millis();
    WiFi.disconnect();
    WiFi.begin("Wokwi-GUEST", "", 6);
  }

  wifiWasConnected = connected;
  if (connected && webStarted) server.handleClient();
}

// ---------- Khởi tạo và vòng lặp ----------

bool setupDoor() {
  Serial.begin(115200);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();

  bool servoOk = ledcSetup(SERVO_CH, 50, 14) > 0;
  bool buzzerOk = ledcSetup(BUZZER_CH, 1500, 10) > 0;

  if (!servoOk || !buzzerOk) {
    printLine(0, "PWM ERROR"); printLine(1, "Kiem tra Serial");
    Serial.println("Loi khoi tao PWM!");
    return false;
  }

  ledcAttachPin(SERVO_PIN, SERVO_CH);
  ledcAttachPin(BUZZER_PIN, BUZZER_CH);
  servoAngle(0); ledcWrite(BUZZER_CH, 0);

  if (!loadPassword()) {
    printLine(0, "Loi NVS!"); printLine(1, "Cua giu khoa");
    Serial.println("Khong tai duoc mat khau.");
    return false;
  }

  ready = true; setMode(LOCKED); draw();
  return true;
}

void setup() {
  if (setupDoor()) setupWeb();
}

void loop() {
  if (!ready) return;
  updateTimers();
  handleKey(keypad.getKey());
  updateWeb();
  updateTimers();
  if (dirty) draw();
}