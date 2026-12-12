/*
 * LAB 17 - BAI TAP MO RONG 2: VU METER XANH -> VANG -> DO
 * ESP32-S3: ring 16 LED GPIO38, FX GPIO4, bien tro GPIO1 (ADC1).
 * Giu nguyen 5 hieu ung goc; chuyen sang VU meter bang nut FX.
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
const char* NAMES[] = {"Rainbow", "Comet", "Color wipe", "Theater chase", "Dong ho giay", "VU meter"};
uint32_t frame = 0;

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
    case 5: {
      // Bien tro dung lam muc tin hieu. 0 = tat, 4095 = sang ca 16 LED.
      int raw = analogRead(POT_PIN);
      int level = map(raw, 0, 4095, 0, NUM_PIX);
      level = constrain(level, 0, NUM_PIX);
      for (int i = 0; i < NUM_PIX; i++) {
        uint32_t color = 0;
        if (i < level) {
          if (i < 6) color = ring.Color(0, 180, 0);          // xanh
          else if (i < 11) color = ring.Color(200, 110, 0); // vang/cam
          else color = ring.Color(220, 0, 0);               // do
        }
        ring.setPixelColor(i, color);
      }
      static unsigned long logTime = 0;
      if (millis() - logTime >= 500) {
        logTime = millis();
        Serial.printf("VU: ADC=%4d  LED=%2d/%d\r\n", raw, level, NUM_PIX);
      }
      break;
    }
  }
  ring.show();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  ring.begin(); ring.setBrightness(120); ring.show();
  Serial.printf("Hieu ung: %s\r\n", NAMES[effect]);
}

void loop() {
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) {
    tb = millis(); last = b;
    if (b == LOW) { effect = (effect + 1) % N_EFFECTS; frame = 0; Serial.printf("Hieu ung: %s\r\n", NAMES[effect]); }
  }
  // Trong VU meter, bien tro dieu khien muc; cac hieu ung goc van dung de chinh toc do.
  int period = effect == 5 ? 40 : map(analogRead(POT_PIN), 0, 4095, 10, 200);
  static unsigned long t = 0;
  if (millis() - t >= (unsigned long)period) { t = millis(); frame++; render(); }
}
