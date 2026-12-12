/*
 * LAB 30 - Bài tập mở rộng 2: rắn săn mồi (Snake).
 * Joystick đổi hướng, ăn mồi tăng chiều dài; đụng tường/thân là thua.
 * SEL chơi lại. Bài độc lập, không giới hạn 30 s và không lưu Preferences.
 * VERT/HORZ/SEL: GPIO1/2/4; OLED SDA/SCL: 41/40; buzzer: 18.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

constexpr int VERT_PIN = 1, HORZ_PIN = 2, SEL_PIN = 4, BUZZER = 18;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
int cx = 2048, cy = 2048;
bool ready = false;

// Chuẩn hoá hai trục, loại rung trong vùng chết ±8% quanh tâm đo được.
float axis(int raw, int center) {
  float v = (raw - center) / 2048.0f;
  return fabsf(v) < 0.08f ? 0.0f : constrain(v, -1.0f, 1.0f);
}

// Chỉ phát một sự kiện khi nhấn ổn định 50 ms, kể cả khi giữ nút lâu.
bool selectPressed(uint32_t now) {
  static int lastRaw = HIGH, stable = HIGH;
  static uint32_t changedAt = 0;
  int raw = digitalRead(SEL_PIN);
  if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
  if (raw != stable && uint32_t(now - changedAt) >= 50) {
    stable = raw;
    return stable == LOW;
  }
  return false;
}

bool setupHardware() {
  Serial.begin(115200);
  pinMode(SEL_PIN, INPUT_PULLUP);
  pinMode(HORZ_PIN, INPUT); pinMode(VERT_PIN, INPUT);
  pinMode(BUZZER, OUTPUT); digitalWrite(BUZZER, LOW);
  analogReadResolution(12);
  // Để joystick ở giữa khi khởi động; lấy trung bình để bù lệch tâm.
  long sx = 0, sy = 0;
  for (int i = 0; i < 16; ++i) {
    sx += analogRead(HORZ_PIN); sy += analogRead(VERT_PIN);
  }
  cx = sx / 16; cy = sy / 16;
  Wire.begin(41, 40);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Khong khoi tao duoc OLED!"); return false;
  }
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1); oled.setTextWrap(false);
  return true;
}

constexpr int COLS = 32, ROWS = 12, CELL = 4, TOP = 16;
constexpr int CAPACITY = COLS * ROWS;
constexpr uint32_t STEP_MS = 150;
struct Cell { uint8_t x, y; };
enum Direction { RIGHT, DOWN, LEFT, UP };
Cell snake[CAPACITY], food;
uint16_t length = 3, score = 0;
Direction direction = RIGHT, nextDirection = RIGHT;
bool over = false, won = false, turnQueued = false;
uint32_t stepMs = 0, frameMs = 0;

bool same(Cell a, Cell b) { return a.x == b.x && a.y == b.y; }
bool occupied(Cell c, int count) {
  for (int i = 0; i < count; ++i) if (same(snake[i], c)) return true;
  return false;
}

bool newFood() {
  int freeCount = CAPACITY - length;
  if (freeCount <= 0) return false;
  // Chọn trong các ô trống, tránh vòng lặp thử ngẫu nhiên khi bàn gần đầy.
  int target = random(freeCount);
  for (int y = 0; y < ROWS; ++y) for (int x = 0; x < COLS; ++x) {
    Cell c = {uint8_t(x), uint8_t(y)};
    if (!occupied(c, length) && target-- == 0) { food = c; return true; }
  }
  return false;
}

void restart(uint32_t now) {
  length = 3; score = 0; over = won = turnQueued = false;
  direction = nextDirection = RIGHT;
  for (int i = 0; i < length; ++i) snake[i] = {uint8_t(16 - i), 6};
  stepMs = frameMs = now; newFood();
}

void readDirection() {
  if (turnQueued) return;  // Tối đa một lần rẽ trước mỗi bước tiến.
  float x = -axis(analogRead(HORZ_PIN), cx);
  float y = -axis(analogRead(VERT_PIN), cy);
  if (x == 0 && y == 0) return;
  Direction requested = fabsf(x) >= fabsf(y) ? (x > 0 ? RIGHT : LEFT) : (y > 0 ? DOWN : UP);
  if (requested != direction && (int(requested) + 2) % 4 != int(direction)) {
    nextDirection = requested; turnQueued = true;
  }
}

void finishGame(bool victory) {
  over = true; won = victory;
  tone(BUZZER, victory ? 2200 : 400, 400);
  Serial.printf("%s | Diem: %u | Do dai: %u\n", won ? "THANG" : "THUA", score, length);
}

void moveSnake() {
  direction = nextDirection; turnQueued = false;
  int x = snake[0].x, y = snake[0].y;
  if (direction == RIGHT) ++x; else if (direction == LEFT) --x;
  else if (direction == DOWN) ++y; else --y;
  if (x < 0 || x >= COLS || y < 0 || y >= ROWS) { finishGame(false); return; }
  Cell head = {uint8_t(x), uint8_t(y)};
  bool grows = same(head, food);
  // Đuôi sẽ rời ô cũ nếu không ăn mồi: ô đó được phép đi vào.
  if (occupied(head, grows ? length : length - 1)) { finishGame(false); return; }
  if (grows && length < CAPACITY) { ++length; ++score; }
  for (int i = length - 1; i > 0; --i) snake[i] = snake[i - 1];
  snake[0] = head;
  if (grows) {
    tone(BUZZER, 1800, 60);
    if (!newFood()) finishGame(true);
  }
}

void render() {
  oled.clearDisplay(); oled.setTextSize(1); oled.setCursor(0, 0);
  oled.printf("S:%u Len:%u", score, length);
  oled.drawFastHLine(0, 12, 128, SSD1306_WHITE);
  if (over) {
    oled.setTextSize(2); oled.setCursor(won ? 22 : 10, 26); oled.print(won ? "YOU WIN" : "GAME OVER");
    oled.setTextSize(1); oled.setCursor(16, 54); oled.print("Nhan SEL choi lai");
  } else {
    oled.drawCircle(food.x * CELL + 2, TOP + food.y * CELL + 2, 1, SSD1306_WHITE);
    for (int i = 0; i < length; ++i)
      oled.fillRect(snake[i].x * CELL, TOP + snake[i].y * CELL, i == 0 ? 4 : 3, i == 0 ? 4 : 3, SSD1306_WHITE);
  }
  oled.display();
}

void setup() {
  ready = setupHardware(); if (!ready) return;
  randomSeed(esp_random()); restart(millis()); render();
}

void loop() {
  if (!ready) return;
  uint32_t now = millis();
  bool pressed = selectPressed(now);
  if (over && pressed) restart(now);
  if (!over) {
    readDirection();
    if (uint32_t(now - stepMs) >= STEP_MS) { stepMs = now; moveSnake(); }
  }
  if (uint32_t(now - frameMs) >= 30) { frameMs = now; render(); }
}
