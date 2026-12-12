/*
 * LAB 30 - Joystick + OLED: trò chơi "ăn mồi"
 * Joystick VERT GPIO1, HORZ GPIO2, SEL GPIO4 | OLED I2C | Buzzer GPIO18
 * Di chuyển chấm, ăn mồi để ghi điểm trước khi hết 30 s. Nhấn SEL để chơi lại.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define VERT_PIN 1
#define HORZ_PIN 2
#define SEL_PIN 4
#define BUZZER 18
Adafruit_SSD1306 oled(128, 64, &Wire, -1);

float px = 64, py = 36; int fx, fy, score = 0;
unsigned long startMs; bool over = false;
const unsigned long GAME_MS = 30000;
int cx = 2048, cy = 2048;      // tâm joystick đo khi khởi động

void newFood() { fx = random(4, 124); fy = random(14, 60); }
void restart() { px = 64; py = 36; score = 0; over = false; startMs = millis(); newFood(); }

float axis(int raw, int center) {      // chuẩn hoá -1..1 có vùng chết
  float v = (raw - center) / 2048.0;
  return fabs(v) < 0.08 ? 0 : constrain(v, -1, 1);
}

void setup() {
  Serial.begin(115200);
  pinMode(SEL_PIN, INPUT_PULLUP);
  Wire.begin(41, 40);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C); oled.setTextColor(SSD1306_WHITE);
  cx = analogRead(HORZ_PIN); cy = analogRead(VERT_PIN);
  randomSeed(esp_random());
  restart();
}

void loop() {
  if (digitalRead(SEL_PIN) == LOW && over) restart();
  unsigned long left = over ? 0 : GAME_MS - min(GAME_MS, millis() - startMs);
  if (!over && left == 0) { over = true; tone(BUZZER, 400, 400); Serial.printf("Het gio! Diem: %d\n", score); }

  if (!over) {
    // Trên Wokwi: kéo lên -> VERT tăng, kéo trái -> HORZ tăng (đổi dấu nếu thấy ngược)
    px -= axis(analogRead(HORZ_PIN), cx) * 3;
    py -= axis(analogRead(VERT_PIN), cy) * 3;
    px = constrain(px, 2, 125); py = constrain(py, 12, 61);
    if (abs(px - fx) < 5 && abs(py - fy) < 5) { score++; tone(BUZZER, 1800, 60); newFood(); }
  }

  oled.clearDisplay();
  oled.setTextSize(1); oled.setCursor(0, 0); oled.printf("Diem:%d  Time:%lus", score, left / 1000);
  oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);
  if (over) {
    oled.setTextSize(2); oled.setCursor(10, 24); oled.print("GAME OVER");
    oled.setTextSize(1); oled.setCursor(18, 50); oled.print("Nhan SEL choi lai");
  } else {
    oled.drawCircle(fx, fy, 2, SSD1306_WHITE);
    oled.fillRect(px - 2, py - 2, 5, 5, SSD1306_WHITE);
  }
  oled.display();
  delay(30);
}
