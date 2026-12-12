/*
 * LAB 06 - LED RGB: trộn màu bằng 3 kênh PWM
 * RGB (cathode chung): R=GPIO17, G=GPIO16, B=GPIO15
 * Nút GPIO4: đổi chế độ (bảng màu -> cầu vồng HSV). Biến trở GPIO1: độ sáng tổng.
 */
#include <Arduino.h>

#define PIN_R 17
#define PIN_G 16
#define PIN_B 15
#define POT_PIN 1
#define BTN_PIN 4

struct Color { const char* name; uint8_t r, g, b; };
const Color PALETTE[] = {
  {"Do", 255, 0, 0}, {"Xanh la", 0, 255, 0}, {"Xanh duong", 0, 0, 255},
  {"Vang", 255, 180, 0}, {"Tim", 160, 0, 255}, {"Cyan", 0, 255, 255}, {"Trang", 255, 255, 255}
};
const int N_COLORS = sizeof(PALETTE) / sizeof(PALETTE[0]);
int mode = 0;          // 0..N_COLORS-1: màu cố định, N_COLORS: cầu vồng
uint16_t hue = 0;

void setRGB(uint8_t r, uint8_t g, uint8_t b, float bright) {
  ledcWrite(0, r * bright); ledcWrite(1, g * bright); ledcWrite(2, b * bright);
}

// HSV -> RGB (h: 0..359, s=v=1)
void hsv2rgb(uint16_t h, uint8_t& r, uint8_t& g, uint8_t& b) {
  float x = 1 - fabs(fmod(h / 60.0, 2) - 1);
  float rf = 0, gf = 0, bf = 0;
  if (h < 60) { rf = 1; gf = x; } else if (h < 120) { rf = x; gf = 1; }
  else if (h < 180) { gf = 1; bf = x; } else if (h < 240) { gf = x; bf = 1; }
  else if (h < 300) { rf = x; bf = 1; } else { rf = 1; bf = x; }
  r = rf * 255; g = gf * 255; b = bf * 255;
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  const int pins[3] = {PIN_R, PIN_G, PIN_B};
  for (int ch = 0; ch < 3; ch++) { ledcSetup(ch, 5000, 8); ledcAttachPin(pins[ch], ch); }
  Serial.println("LAB 06 - Nhan nut doi mau, xoay bien tro doi do sang");
  Serial.printf("Mau: %s\n", PALETTE[0].name);
}

void loop() {
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) {
    tb = millis(); last = b;
    if (b == LOW) {
      mode = (mode + 1) % (N_COLORS + 1);
      Serial.printf("Mau: %s\n", mode < N_COLORS ? PALETTE[mode].name : "Cau vong (HSV)");
    }
  }
  float bright = analogRead(POT_PIN) / 4095.0;
  if (mode < N_COLORS) {
    setRGB(PALETTE[mode].r, PALETTE[mode].g, PALETTE[mode].b, bright);
  } else {
    static unsigned long th = 0;
    if (millis() - th > 15) { th = millis(); hue = (hue + 1) % 360; }
    uint8_t r, g, bl; hsv2rgb(hue, r, g, bl);
    setRGB(r, g, bl, bright);
  }
}
