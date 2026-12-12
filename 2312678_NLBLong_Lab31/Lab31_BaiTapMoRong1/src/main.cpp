/*
 * LAB 31 - Bài tập mở rộng 1: tăng bước nhảy khi xoay nhanh.
 * CLK/DT/SW: GPIO4/5/6; LCD SDA/SCL: GPIO41/40, địa chỉ 0x27.
 * LED GPIO17 qua 220 ohm, buzzer GPIO18. Nhấn SW để vào/thoát chỉnh.
 * Mỗi thư mục là một bài độc lập từ bài gốc.
 * Khi chỉnh: chậm x1, dưới 150 ms x2, dưới 50 ms x5; đổi chiều về x1.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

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
volatile int32_t acceleratedDelta = 0;
volatile int lastDirection = 0;
volatile uint8_t isrMultiplier = 1;
int currentMultiplier = 1;

void IRAM_ATTR onClk() {
  uint32_t now = micros();
  int direction = digitalRead(ENC_DT) == HIGH ? 1 : -1;
  portENTER_CRITICAL_ISR(&encoderMux);
  uint32_t interval = uint32_t(now - lastEdgeUs);
  // Bỏ cạnh quá sát nhau; phép trừ unsigned vẫn đúng khi micros() tràn.
  if (edgeSeen && interval < 1000) { portEXIT_CRITICAL_ISR(&encoderMux); return; }
  int multiplier = 1;
  if (edgeSeen && direction == lastDirection) {
    if (interval < 50000) multiplier = 5;
    else if (interval < 150000) multiplier = 2;
  }
  int32_t weighted = acceleratedDelta + direction * multiplier;
  acceleratedDelta = weighted < -1000 ? -1000 : (weighted > 1000 ? 1000 : weighted);
  lastDirection = direction; isrMultiplier = multiplier;
  int32_t raw = encDelta + direction;
  encDelta = raw < -1000 ? -1000 : (raw > 1000 ? 1000 : raw);
  lastEdgeUs = now; edgeSeen = true;
  portEXIT_CRITICAL_ISR(&encoderMux);
  // Không in LCD/Serial, không điều khiển PWM hoặc ghi flash trong ISR.
}

int32_t takeEncoderDelta() {
  portENTER_CRITICAL(&encoderMux);
  int32_t delta = encDelta; encDelta = 0;
  if (editing) { delta = acceleratedDelta; currentMultiplier = isrMultiplier; }
  else currentMultiplier = 1;
  acceleratedDelta = 0;
  portEXIT_CRITICAL(&encoderMux);
  return delta;
}

void resetEncoder() {
  portENTER_CRITICAL(&encoderMux);
  encDelta = 0; edgeSeen = false;
  acceleratedDelta = 0; lastDirection = 0; isrMultiplier = 1;
  currentMultiplier = 1;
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

void printLine(int row, const char* text) {
  char line[17];
  snprintf(line, sizeof(line), "%-16.16s", text);
  lcd.setCursor(0, row); lcd.print(line);  // Ghi đúng 16 cột, xoá ký tự dư.
}

void draw() {
  char line[32];
  snprintf(line, sizeof(line), "%c%s", editing ? '*' : '>', items[sel].name);
  printLine(0, line);
  snprintf(line, sizeof(line), "%6d [%d/%d] x%d", items[sel].value, sel + 1, N, currentMultiplier);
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
    editing = !editing;
    resetEncoder(); draw();
  }
}
