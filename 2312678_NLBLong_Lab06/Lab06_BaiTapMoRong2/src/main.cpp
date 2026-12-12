/*
 * LAB 06 - BAI TAP MO RONG 2: THEM 3 BIEN TRO CHINH R/G/B
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LED RGB cathode chung: R=GPIO17, G=GPIO16, B=GPIO15; COM=GND.
 * Bien tro sang tong: GPIO1 (ADC1); MODE: GPIO4/GND (INPUT_PULLUP).
 * Ba bien tro moi: potR=GPIO2, potG=GPIO5, potB=GPIO6 (ADC1).
 * Moi bien tro: VCC=3V3, GND=GND, SIG noi GPIO tuong ung.
 *
 * MODE doi qua 7 mau co dinh -> HSV -> RGB TRUC TIEP -> lap lai.
 * O RGB TRUC TIEP, ba bien tro moi dieu khien rieng R/G/B.
 * Bien tro GPIO1 van dieu chinh do sang tong cho moi che do.
 * PWM: 5000 Hz, 8 bit (0..255). Khong dung delay().
 * Serial 115200, dung \r\n de xuong dong.
 */
#include <Arduino.h>
#include <math.h>

#define PIN_R 17
#define PIN_G 16
#define PIN_B 15
#define POT_PIN 1
#define BTN_PIN 4
#define POT_R_PIN 2
#define POT_G_PIN 5
#define POT_B_PIN 6

struct Color { const char* name; uint8_t r, g, b; };
const Color PALETTE[] = {
  {"Do", 255, 0, 0}, {"Xanh la", 0, 255, 0}, {"Xanh duong", 0, 0, 255},
  {"Vang", 255, 180, 0}, {"Tim", 160, 0, 255},
  {"Cyan", 0, 255, 255}, {"Trang", 255, 255, 255}
};
const int N_COLORS = sizeof(PALETTE) / sizeof(PALETTE[0]);
const int RGB_DIRECT_MODE = N_COLORS + 1;
int mode = 0; // 0..6: bang mau; 7: HSV; 8: RGB truc tiep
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

uint8_t readColorPot(int pin) {
  return (uint8_t)((uint32_t)analogRead(pin) * 255UL / 4095UL);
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
  Serial.print("LAB 06 - MO RONG 2: BA BIEN TRO R/G/B\r\n");
  Serial.print("Nhan MODE 8 lan tu DO de toi RGB TRUC TIEP\r\n");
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
      mode = (mode + 1) % (N_COLORS + 2);
      const char* label = mode < N_COLORS ? PALETTE[mode].name :
                          (mode == N_COLORS ? "Cau vong (HSV)" : "RGB TRUC TIEP");
      Serial.printf("Che do: %s\r\n", label);
    }
  }

  float bright = analogRead(POT_PIN) / 4095.0f;
  if (mode == RGB_DIRECT_MODE) {
    uint8_t r = readColorPot(POT_R_PIN);
    uint8_t g = readColorPot(POT_G_PIN);
    uint8_t b = readColorPot(POT_B_PIN);
    setRGB(r, g, b, bright);
    static unsigned long lastPrint = 0;
    if (now - lastPrint >= 500) {
      lastPrint = now;
      Serial.printf("RGB: R=%3u G=%3u B=%3u | Sang tong=%3u%%\r\n",
                    r, g, b, (unsigned)(bright * 100.0f));
    }
  } else if (mode < N_COLORS) {
    setRGB(PALETTE[mode].r, PALETTE[mode].g, PALETTE[mode].b, bright);
  } else {
    static unsigned long th = 0;
    if (now - th >= 15) { th = now; hue = (hue + 1) % 360; }
    uint8_t r, g, b;
    hsv2rgb(hue, r, g, b);
    setRGB(r, g, b, bright);
  }
}
