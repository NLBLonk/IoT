/*
 * LAB 17 - BAI TAP MO RONG 1: HIEU UNG LUA NGAU NHIEN
 * ESP32-S3: ring 16 LED GPIO38, FX GPIO4, bien tro toc do GPIO1.
 * Giu nguyen 5 hieu ung goc va them "Lua ngau nhien".
 */
/*
 * LAB 17 - Vòng LED NeoPixel (WS2812) 16 điểm: hiệu ứng ánh sáng
 * DIN GPIO38. Nút GPIO4: đổi hiệu ứng. Biến trở GPIO1: tốc độ.
 */
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define RING_PIN 38
#define NUM_PIX  16
#define BTN_PIN  4
#define POT_PIN  1

Adafruit_NeoPixel ring(NUM_PIX, RING_PIN, NEO_GRB + NEO_KHZ800);
int effect = 0; const int N_EFFECTS = 6;
const char* NAMES[] = {"Rainbow", "Comet", "Color wipe", "Theater chase", "Dong ho giay", "Lua ngau nhien"};
uint32_t frame = 0;
uint8_t fireHeat[NUM_PIX] = {0};

// Sinh cac muc nhiet ngau nhien, lam muot theo frame de LED nhap nhay nhu lua.
void renderFire() {
  for (int i = 0; i < NUM_PIX; i++) {
    uint8_t target = (uint8_t)random(45, 256);
    fireHeat[i] = (uint8_t)((fireHeat[i] * 2U + target) / 3U);
    uint8_t red = fireHeat[i];
    uint8_t green = fireHeat[i] > 80 ? (fireHeat[i] - 80) * 3 / 5 : 0;
    uint8_t blue = fireHeat[i] > 220 ? (fireHeat[i] - 220) / 2 : 0;
    ring.setPixelColor(i, ring.Color(red, green, blue));
  }
}


uint32_t wheel(uint8_t p) {           // bánh xe màu 0..255
  p = 255 - p;
  if (p < 85) return ring.Color(255 - p * 3, 0, p * 3);
  if (p < 170) { p -= 85; return ring.Color(0, p * 3, 255 - p * 3); }
  p -= 170; return ring.Color(p * 3, 255 - p * 3, 0);
}

void render() {
  switch (effect) {
    case 0: for (int i = 0; i < NUM_PIX; i++) ring.setPixelColor(i, wheel((i * 256 / NUM_PIX + frame * 4) & 255)); break;
    case 1: {
      int headPos = frame % NUM_PIX;
      for (int i = 0; i < NUM_PIX; i++) {
        int d = (headPos - i + NUM_PIX) % NUM_PIX;   // khoảng cách tới đầu sao chổi
        uint8_t v = d < 6 ? 255 >> d : 0;
        ring.setPixelColor(i, ring.Color(0, v / 2, v));
      }
      break;
    }
    case 2: {
      int n = frame % (NUM_PIX * 2);
      uint32_t c = (frame / (NUM_PIX * 2)) % 2 ? ring.Color(255, 60, 0) : ring.Color(0, 200, 80);
      for (int i = 0; i < NUM_PIX; i++) ring.setPixelColor(i, i < n % NUM_PIX || n >= NUM_PIX ? c : 0);
      break;
    }
    case 3: for (int i = 0; i < NUM_PIX; i++) ring.setPixelColor(i, (i + frame) % 3 == 0 ? ring.Color(255, 0, 80) : 0); break;
    case 4: {
      int sec = (millis() / 1000) % 60;
      ring.clear();
      ring.setPixelColor(sec * NUM_PIX / 60, ring.Color(255, 255, 255));
      ring.setPixelColor(0, ring.Color(80, 0, 0));
      break;
    }
    case 5: renderFire(); break;
  }
  ring.show();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  ring.begin(); ring.setBrightness(120); ring.show();
  randomSeed(micros());
  Serial.printf("Hieu ung: %s\r\n", NAMES[effect]);
}

void loop() {
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) {
    tb = millis(); last = b;
    if (b == LOW) { effect = (effect + 1) % N_EFFECTS; frame = 0; Serial.printf("Hieu ung: %s\r\n", NAMES[effect]); }
  }
  int period = map(analogRead(POT_PIN), 0, 4095, 10, 200);   // ms / khung hình
  static unsigned long t = 0;
  if (millis() - t >= (unsigned long)period) { t = millis(); frame++; render(); }
}
