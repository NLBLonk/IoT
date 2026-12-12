/*
 * LAB 30 - Bài tập mở rộng 1: lưu điểm cao nhất bằng Preferences.
 * Giữ game ăn mồi 30 giây. Chỉ ghi NVS khi hết ván và có kỷ lục mới.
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

#include <Preferences.h>
Preferences preferences;
bool nvsReady = false, nvsError = false, over = false;
uint32_t highScore = 0, score = 0, startMs = 0, frameMs = 0;
constexpr uint32_t GAME_MS = 30000;
float px = 64, py = 42;
int fx = 0, fy = 0;

void newFood() { fx = random(4, 124); fy = random(24, 60); }
void restart(uint32_t now) {
  px = 64; py = 42; score = 0; over = false;
  startMs = frameMs = now; newFood();
}

void finishGame() {
  if (over) return;
  over = true;
  if (score > highScore) {
    highScore = score;
    if (nvsReady) {
      nvsError = preferences.putUInt("best", highScore) != sizeof(uint32_t);
      Serial.println(nvsError ? "Loi ghi ky luc vao NVS!" : "Da luu ky luc moi.");
    }
  }
  tone(BUZZER, 400, 400);
  Serial.printf("Het gio! Diem: %lu | Ky luc: %lu\n",
                (unsigned long)score, (unsigned long)highScore);
}

void render(uint32_t now) {
  uint32_t elapsed = uint32_t(now - startMs);
  uint32_t left = over || elapsed >= GAME_MS ? 0 : GAME_MS - elapsed;
  oled.clearDisplay(); oled.setTextSize(1); oled.setCursor(0, 0);
  oled.printf("S:%lu H:%lu", (unsigned long)score, (unsigned long)highScore);
  oled.setCursor(0, 8);
  oled.printf("Time:%lus%s", (unsigned long)((left + 999) / 1000), nvsError ? " NVS ERR" : "");
  oled.drawFastHLine(0, 19, 128, SSD1306_WHITE);
  if (over) {
    oled.setTextSize(2); oled.setCursor(10, 28); oled.print("GAME OVER");
    oled.setTextSize(1); oled.setCursor(16, 54); oled.print("Nhan SEL choi lai");
  } else {
    oled.drawCircle(fx, fy, 2, SSD1306_WHITE);
    oled.fillRect(int(px) - 2, int(py) - 2, 5, 5, SSD1306_WHITE);
  }
  oled.display();
}

void setup() {
  ready = setupHardware(); if (!ready) return;
  nvsReady = preferences.begin("lab30-game", false);
  nvsError = !nvsReady;
  if (nvsReady) highScore = preferences.getUInt("best", 0);
  else Serial.println("Khong mo duoc NVS, ky luc chi giu trong RAM.");
  randomSeed(esp_random()); restart(millis()); render(millis());
}

void loop() {
  if (!ready) return;
  uint32_t now = millis();
  bool pressed = selectPressed(now);
  if (!over && uint32_t(now - startMs) >= GAME_MS) finishGame();
  if (over && pressed) restart(now);
  if (uint32_t(now - frameMs) < 30) return;
  frameMs = now;
  if (!over) {
    // Wokwi: kéo trái/lên làm giá trị analog tăng nên trừ giá trị trục.
    px = constrain(px - axis(analogRead(HORZ_PIN), cx) * 3, 2.0f, 125.0f);
    py = constrain(py - axis(analogRead(VERT_PIN), cy) * 3, 22.0f, 61.0f);
    if (fabsf(px - fx) < 5 && fabsf(py - fy) < 5) {
      ++score; tone(BUZZER, 1800, 60); newFood();
    }
  }
  render(now);
}
