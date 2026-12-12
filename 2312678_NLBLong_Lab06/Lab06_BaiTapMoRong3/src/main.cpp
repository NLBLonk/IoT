/*
 * LAB 06 - BAI TAP MO RONG 3: HIEU UNG NHIP THO CHO MAU DANG CHON
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LED RGB cathode chung: R=GPIO17, G=GPIO16, B=GPIO15; COM=GND.
 * Bien tro sang tong: SIG=GPIO1 (ADC1), VCC=3V3, GND=GND.
 * Nut MODE: GPIO4 / GND (INPUT_PULLUP).
 *
 * Nhan MODE doi 7 mau co dinh va cau vong HSV nhu bai goc.
 * Mau hien tai se sang dan - toi dan (nhip tho) chu ky 2000 ms.
 * Bien tro dieu chinh do sang toi da cua hieu ung nhip tho.
 * PWM: 3 kenh, 5000 Hz, 8 bit. Dung millis(), khong delay().
 * Serial 115200, dung \r\n de xuong dong.
 */
#include <Arduino.h>
#include <math.h>

#define PIN_R 17
#define PIN_G 16
#define PIN_B 15
#define POT_PIN 1
#define BTN_PIN 4

const unsigned long BREATH_MS = 2000;
const float PI_F = 3.14159265358979323846f;

struct Color { const char* name; uint8_t r, g, b; };
const Color PALETTE[] = {
  {"Do", 255, 0, 0}, {"Xanh la", 0, 255, 0}, {"Xanh duong", 0, 0, 255},
  {"Vang", 255, 180, 0}, {"Tim", 160, 0, 255},
  {"Cyan", 0, 255, 255}, {"Trang", 255, 255, 255}
};
const int N_COLORS = sizeof(PALETTE) / sizeof(PALETTE[0]);
int mode = 0;
uint16_t hue = 0;

void setRGB(uint8_t r, uint8_t g, uint8_t b, float bright) {
  ledcWrite(0, (uint8_t)(r * bright));
  ledcWrite(1, (uint8_t)(g * bright));
  ledcWrite(2, (uint8_t)(b * bright));
}

void hsv2rgb(uint16_t h, uint8_t& r, uint8_t& g, uint8_t& b) {
  float x = 1 - fabs(fmod(h / 60.0, 2) - 1);
  float rf = 0, gf = 0, bf = 0;
  if (h < 60) { rf = 1; gf = x; }
  else if (h < 120) { rf = x; gf = 1; }
  else if (h < 180) { gf = 1; bf = x; }
  else if (h < 240) { gf = x; bf = 1; }
  else if (h < 300) { rf = x; bf = 1; }
  else { rf = 1; bf = x; }
  r = rf * 255; g = gf * 255; b = bf * 255;
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  analogReadResolution(12);
  const int pins[3] = {PIN_R, PIN_G, PIN_B};
  for (int ch = 0; ch < 3; ch++) {
    ledcSetup(ch, 5000, 8);
    ledcAttachPin(pins[ch], ch);
  }
  Serial.print("LAB 06 - MO RONG 3: NHIP THO THEO MAU\r\n");
  Serial.print("Nhan MODE doi mau; xoay bien tro chinh do sang\r\n");
  Serial.printf("Mau: %s\r\n", PALETTE[0].name);
}

void loop() {
  static int lastRaw = HIGH, stable = HIGH;
  static unsigned long lastChange = 0;
  unsigned long now = millis();
  int raw = digitalRead(BTN_PIN);
  if (raw != lastRaw) { lastRaw = raw; lastChange = now; }
  if (now - lastChange >= 50 && stable != raw) {
    stable = raw;
    if (stable == LOW) {
      mode = (mode + 1) % (N_COLORS + 1);
      Serial.printf("Mau: %s\r\n", mode < N_COLORS ? PALETTE[mode].name : "Cau vong (HSV)");
    }
  }

  // Dung ham cos de tao nhip tho mem, 0 -> 1 -> 0 moi 2 giay
  float phase = (now % BREATH_MS) / (float)BREATH_MS;
  float breath = 0.5f - 0.5f * cosf(2.0f * PI_F * phase);
  float bright = (analogRead(POT_PIN) / 4095.0f) * breath;

  if (mode < N_COLORS) {
    setRGB(PALETTE[mode].r, PALETTE[mode].g, PALETTE[mode].b, bright);
  } else {
    static unsigned long th = 0;
    if (now - th >= 15) { th = now; hue = (hue + 1) % 360; }
    uint8_t r, g, b;
    hsv2rgb(hue, r, g, b);
    setRGB(r, g, b, bright);
  }
}
