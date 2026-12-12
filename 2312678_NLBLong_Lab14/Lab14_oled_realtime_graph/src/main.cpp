/*
 * LAB 14 - Vẽ đồ thị thời gian thực trên OLED (bộ đệm vòng)
 * Biến trở GPIO1 -> đồ thị cuộn 128 điểm; nút GPIO4 tạm dừng/tiếp tục.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define POT_PIN 1
#define BTN_PIN 4
Adafruit_SSD1306 oled(128, 64, &Wire, -1);

const int W = 128, GRAPH_TOP = 12, GRAPH_H = 52;
uint16_t buf[W];
int head = 0, count = 0;
bool paused = false;

void push(uint16_t v) { buf[head] = v; head = (head + 1) % W; if (count < W) count++; }

void draw() {
  oled.clearDisplay();
  uint16_t last = buf[(head - 1 + W) % W];
  uint16_t mn = 4095, mx = 0; uint32_t sum = 0;
  for (int i = 0; i < count; i++) { int idx = (head - count + i + W) % W; mn = min(mn, buf[idx]); mx = max(mx, buf[idx]); sum += buf[idx]; }
  oled.setCursor(0, 0);
  oled.printf("%4u avg%4lu %s", last, count ? sum / count : 0, paused ? "PAUSE" : "");
  oled.drawFastHLine(0, GRAPH_TOP - 1, W, SSD1306_WHITE);
  int prevX = -1, prevY = 0;
  for (int i = 0; i < count; i++) {
    int idx = (head - count + i + W) % W;
    int x = W - count + i;
    int y = GRAPH_TOP + GRAPH_H - 1 - (long)buf[idx] * (GRAPH_H - 1) / 4095;
    if (prevX >= 0) oled.drawLine(prevX, prevY, x, y, SSD1306_WHITE);
    prevX = x; prevY = y;
  }
  // đường trung bình nét đứt
  if (count) {
    int ya = GRAPH_TOP + GRAPH_H - 1 - (long)(sum / count) * (GRAPH_H - 1) / 4095;
    for (int x = 0; x < W; x += 4) oled.drawPixel(x, ya, SSD1306_WHITE);
  }
  oled.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  Wire.begin(41, 40);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { Serial.println("OLED loi"); while (true) delay(1000); }
  oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
}

void loop() {
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) { tb = millis(); last = b; if (b == LOW) paused = !paused; }

  static unsigned long t = 0;
  if (millis() - t < 50) return;   // 20 mẫu/giây
  t = millis();
  if (!paused) {
    uint16_t v = analogRead(POT_PIN);
    push(v);
    Serial.printf("pot:%u\n", v);   // dùng được với Serial Plotter
  }
  draw();
}
