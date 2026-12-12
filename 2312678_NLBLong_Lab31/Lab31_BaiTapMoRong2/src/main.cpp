/*
 * LAB 31 - Bài tập mở rộng 2: lưu thông số menu vào Preferences.
 * CLK/DT/SW: GPIO4/5/6; LCD SDA/SCL: GPIO41/40, địa chỉ 0x27.
 * LED GPIO17 qua 220 ohm, buzzer GPIO18. Nhấn SW để vào/thoát chỉnh.
 * Mỗi thư mục là một bài độc lập từ bài gốc.
 * Chỉ lưu cả bộ thông số khi thoát chỉnh và có thay đổi.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

constexpr int ENC_CLK = 4, ENC_DT = 5, ENC_SW = 6, LED_PIN = 17, BUZZER = 18;
// Arduino-ESP32 2.x: kênh 0/2/6 thuộc các timer 0/1/3 riêng.
constexpr int LED_CH = 0, BUZZER_CH = 6;
LiquidCrystal_I2C lcd(0x27, 16, 2);

struct Item { const char* name; int value, minV, maxV, step; };
Item items[] = {
  {"Do sang LED %", 50, 0, 100, 5},
  {"Tan so coi Hz", 1000, 200, 4000, 100},
  {"Bip (0/1)", 0, 0, 1, 1},
};
constexpr int N = sizeof(items) / sizeof(items[0]);
int sel = 0;
bool editing = false, ready = false;

portMUX_TYPE encoderMux = portMUX_INITIALIZER_UNLOCKED;
volatile int32_t encDelta = 0;
volatile uint32_t lastEdgeUs = 0;
volatile bool edgeSeen = false;

void IRAM_ATTR onClk() {
  uint32_t now = micros();
  int direction = digitalRead(ENC_DT) == HIGH ? 1 : -1;
  portENTER_CRITICAL_ISR(&encoderMux);
  uint32_t interval = uint32_t(now - lastEdgeUs);
  // Bỏ cạnh quá sát nhau; phép trừ unsigned vẫn đúng khi micros() tràn.
  if (edgeSeen && interval < 1000) { portEXIT_CRITICAL_ISR(&encoderMux); return; }
  int32_t raw = encDelta + direction;
  encDelta = raw < -1000 ? -1000 : (raw > 1000 ? 1000 : raw);
  lastEdgeUs = now; edgeSeen = true;
  portEXIT_CRITICAL_ISR(&encoderMux);
  // Không in LCD/Serial, không điều khiển PWM hoặc ghi flash trong ISR.
}

int32_t takeEncoderDelta() {
  portENTER_CRITICAL(&encoderMux);
  int32_t delta = encDelta; encDelta = 0;
  portEXIT_CRITICAL(&encoderMux);
  return delta;
}

void resetEncoder() {
  portENTER_CRITICAL(&encoderMux);
  encDelta = 0; edgeSeen = false;
  portEXIT_CRITICAL(&encoderMux);
}

bool switchPressed(uint32_t now) {
  static int lastRaw = HIGH, stable = HIGH;
  static uint32_t changedAt = 0;
  int raw = digitalRead(ENC_SW);
  if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
  if (raw != stable && uint32_t(now - changedAt) >= 50) {
    stable = raw;
    return stable == LOW;
  }
  return false;
}

Preferences preferences;
struct StoredMenu { uint32_t version; int32_t values[3]; };
static_assert(sizeof(StoredMenu) == 16, "Kich thuoc ban ghi menu");
int savedValues[3] = {50, 1000, 0};
bool nvsReady = false, nvsError = false;

void loadMenu() {
  nvsReady = preferences.begin("lab31-menu", false);
  if (!nvsReady) { nvsError = true; Serial.println("Khong mo duoc NVS; dung mac dinh."); return; }
  size_t size = preferences.getBytesLength("settings");
  if (size == 0) return;  // Chưa lưu lần nào: dùng thông số mặc định.
  StoredMenu record = {};
  bool valid = size == sizeof(record);
  if (valid) valid = preferences.getBytes("settings", &record, sizeof(record)) == sizeof(record);
  if (valid) valid = record.version == 1;
  for (int i = 0; i < N && valid; ++i)
    valid = record.values[i] >= items[i].minV && record.values[i] <= items[i].maxV;
  if (!valid) { nvsError = true; Serial.println("Ban ghi NVS khong hop le; dung mac dinh."); return; }
  for (int i = 0; i < N; ++i) savedValues[i] = items[i].value = record.values[i];
  Serial.println("Da khoi phuc menu tu NVS.");
}

void saveMenu() {
  bool changed = false;
  for (int i = 0; i < N; ++i) if (items[i].value != savedValues[i]) changed = true;
  if (!changed) return;
  if (!nvsReady) { nvsError = true; Serial.println("Chua luu: NVS khong san sang."); return; }
  StoredMenu record = {1, {items[0].value, items[1].value, items[2].value}};
  // Ghi một bản ghi chứa toàn bộ thông số; không ghi mỗi nấc quay.
  if (preferences.putBytes("settings", &record, sizeof(record)) != sizeof(record)) {
    nvsError = true; Serial.println("Loi luu menu! Nhan vao/thoat chinh de thu lai."); return;
  }
  for (int i = 0; i < N; ++i) savedValues[i] = items[i].value;
  nvsError = false; Serial.println("Da luu menu.");
}

void printLine(int row, const char* text) {
  char line[17];
  snprintf(line, sizeof(line), "%-16.16s", text);
  lcd.setCursor(0, row); lcd.print(line);  // Ghi đúng 16 cột, xoá ký tự dư.
}

void draw() {
  char line[32];
  snprintf(line, sizeof(line), "%c%s", editing ? '*' : '>', items[sel].name);
  printLine(0, line);
  snprintf(line, sizeof(line), "%7d [%d/%d] %c", items[sel].value, sel + 1, N, nvsError ? '!' : ' ');
  printLine(1, line);
}

void apply() {
  ledcWrite(LED_CH, items[0].value * 255 / 100);
  // Buzzer dùng timer riêng, không dùng kênh tone() mặc định trùng LED.
  if (items[2].value) ledcWriteTone(BUZZER_CH, items[1].value);
  else ledcWrite(BUZZER_CH, 0);
}

void rotate(int32_t delta) {
  if (delta == 0) return;
  if (editing) {
    Item& item = items[sel];
    int64_t value = int64_t(item.value) + int64_t(delta) * item.step;
    item.value = value < item.minV ? item.minV : (value > item.maxV ? item.maxV : int(value));
    apply(); Serial.printf("%s = %d\n", item.name, item.value);
  } else {
    // Chọn mục từng nấc, không áp dụng acceleration cho việc di chuyển menu.
    sel = (sel + int(delta % N) + N) % N;
  }
  draw();
}

void setup() {
  Serial.begin(115200);
  pinMode(ENC_CLK, INPUT_PULLUP); pinMode(ENC_DT, INPUT_PULLUP); pinMode(ENC_SW, INPUT_PULLUP);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  loadMenu();
  bool ledOk = ledcSetup(LED_CH, 5000, 8) > 0;
  bool buzzerOk = ledcSetup(BUZZER_CH, items[1].value, 10) > 0;
  ready = ledOk && buzzerOk;
  if (!ready) {
    Serial.println("Khong khoi tao duoc PWM!");
    printLine(0, "PWM ERROR"); printLine(1, "Kiem tra Serial"); return;
  }
  ledcAttachPin(LED_PIN, LED_CH); ledcAttachPin(BUZZER, BUZZER_CH);
  resetEncoder();
  attachInterrupt(digitalPinToInterrupt(ENC_CLK), onClk, FALLING);
  apply(); draw();
}

void loop() {
  if (!ready) return;
  rotate(takeEncoderDelta());
  if (switchPressed(millis())) {
    if (editing) saveMenu();
    editing = !editing;
    resetEncoder(); draw();
  }
}
