/*
 * LAB 14 - Bài tập mở rộng 1
 * Board ESP32-S3-DevKitC-1; OLED SSD1306 128x64, 0x3C: SDA41, SCL40.
 * Biến trở GPIO1; PAUSE GPIO4 nối GND, INPUT_PULLUP.
 * Tự động co giãn trục Y theo min/max trong 128 mẫu đang hiển thị.
 * Khi min = max, mở rộng khoảng tối đa 32 ADC mỗi phía, giới hạn 0..4095.
 * Dòng thứ hai hiển thị khoảng Y; đường nét đứt là trung bình cửa sổ.
 * Bộ đệm vòng 128 điểm; lấy mẫu mỗi 50 ms, không dùng delay().
 * PAUSE dừng cả lấy mẫu và lịch sử; nhấn lần nữa để tiếp tục.
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define POT_PIN 1
#define BTN_PIN 4
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
const int W = 128;
const int GRAPH_TOP = 20;
const int GRAPH_H = 64 - GRAPH_TOP;
const uint32_t SAMPLE_MS = 50;
int head = 0, count = 0;
bool paused = false, displayReady = false;
uint32_t lastSample = 0;

int sampleIndex(int chronologicalIndex) {
  return (head - count + chronologicalIndex + W) % W;
}

void advanceHead() {
  head = (head + 1) % W;
  if (count < W) ++count;
}

int valueToY(uint16_t value, uint16_t low, uint16_t high) {
  if (high <= low) return GRAPH_TOP + GRAPH_H / 2;
  const uint16_t bounded = constrain(value, low, high);
  return 63 - uint32_t(bounded - low) * (GRAPH_H - 1) / (high - low);
}

// Mẫu cũ ở bên trái, mẫu mới ở cột 127; chưa đầy thì căn phải.
void drawTrace(const uint16_t values[], uint16_t low, uint16_t high, bool dotted) {
  int previousX = -1, previousY = 0;
  for (int i = 0; i < count; ++i) {
    const int x = W - count + i;
    const int y = valueToY(values[sampleIndex(i)], low, high);
    if (dotted) {
      if (i % 2 == 0 || i == count - 1) oled.drawPixel(x, y, SSD1306_WHITE);
    } else if (previousX < 0) {
      oled.drawPixel(x, y, SSD1306_WHITE);
    } else {
      oled.drawLine(previousX, previousY, x, y, SSD1306_WHITE);
    }
    previousX = x;
    previousY = y;
  }
}

bool updatePause(uint32_t now) {
  static int lastRaw = HIGH, stable = HIGH;
  static uint32_t changedAt = 0;
  const int value = digitalRead(BTN_PIN);
  if (value != lastRaw) { lastRaw = value; changedAt = now; }
  if (value != stable && uint32_t(now - changedAt) >= 50) {
    stable = value;
    if (stable == LOW) {
      paused = !paused;
      lastSample = now; // Khi tiếp tục, chờ đủ 50 ms, không lấy bù dồn mẫu.
      return true;
    }
  }
  return false;
}

bool setupHardware() {
  Serial.begin(115200);
  pinMode(POT_PIN, INPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  analogReadResolution(12);
  Wire.begin(41, 40);
  displayReady = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!displayReady) {
    Serial.println("OLED loi khoi tao; kiem tra bo nho va cau hinh");
    return false;
  }
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setTextWrap(false);
  lastSample = millis();
  return true;
}

void beginFrame() {
  oled.clearDisplay();
  oled.setCursor(0, 0);
}

bool drawEmpty() {
  if (count != 0) return false;
  oled.print(paused ? "Cho mau... PAUSE" : "Cho mau...");
  oled.display();
  return true;
}

uint16_t buf[W] = {};
struct YRange { uint16_t low, high; };

void push(uint16_t value) {
  buf[head] = value;
  advanceHead();
}

YRange findRange() {
  if (count == 0) return {0, 4095};
  uint16_t low = 4095, high = 0;
  for (int i = 0; i < count; ++i) {
    const uint16_t value = buf[sampleIndex(i)];
    low = min(low, value);
    high = max(high, value);
  }
  if (low == high) {
    // Tín hiệu hằng: tạo khoảng khác 0 để tránh chia cho 0.
    const uint16_t value = low;
    low = value >= 32 ? value - 32 : 0;
    high = value <= 4063 ? value + 32 : 4095;
  }
  return {low, high};
}

void draw() {
  beginFrame();
  if (drawEmpty()) return;
  const YRange range = findRange();
  uint32_t sum = 0;
  for (int i = 0; i < count; ++i) sum += buf[sampleIndex(i)];
  const uint16_t average = sum / count;
  const uint16_t last = buf[(head - 1 + W) % W];
  oled.printf("v%4u avg%4u %s", unsigned(last), unsigned(average), paused ? "PAUSE" : "RUN");
  oled.setCursor(0, 8);
  oled.printf("Y:%u..%u", unsigned(range.low), unsigned(range.high));
  oled.drawFastHLine(0, GRAPH_TOP - 1, W, SSD1306_WHITE);
  drawTrace(buf, range.low, range.high, false);
  const int averageY = valueToY(average, range.low, range.high);
  for (int x = 0; x < W; x += 4) oled.drawPixel(x, averageY, SSD1306_WHITE);
  oled.display();
}

void takeSample() {
  const uint16_t value = analogRead(POT_PIN);
  push(value);
  Serial.printf("pot:%u\r\n", unsigned(value));
}

void setup() {
  if (!setupHardware()) return;
  draw();
}

void loop() {
  if (!displayReady) return;
  const uint32_t now = millis();
  bool redraw = updatePause(now);
  if (!paused && uint32_t(now - lastSample) >= SAMPLE_MS) {
    lastSample = now;
    takeSample();
    redraw = true;
  }
  if (redraw) draw();
}
