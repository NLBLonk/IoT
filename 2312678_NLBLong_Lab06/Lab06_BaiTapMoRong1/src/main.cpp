/*
 * LAB 06 - BAI TAP MO RONG 1: NHAP MA MAU #RRGGBB QUA SERIAL
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LED RGB cathode chung: R=GPIO17, G=GPIO16, B=GPIO15; COM=GND.
 * Bien tro sang: SIG=GPIO1 (ADC1), VCC=3V3, GND=GND.
 * Nut MODE: GPIO4 / GND (INPUT_PULLUP).
 *
 * Nhap #RRGGBB (vi du #FF8000), Enter de hien thi mau tu chon.
 * Nhap sai dinh dang: bao loi, khong thay doi mau dang hien thi.
 * Nhan MODE: quay lai bang 7 mau va cau vong HSV nhu bai goc.
 * Bien tro van dieu chinh do sang tong trong moi che do.
 * PWM 3 kenh, 5000 Hz, 8 bit. Khong dung delay().
 * Serial 115200, dung \r\n de xuong dong.
 */
#include <Arduino.h>
#include <math.h>

#define PIN_R 17
#define PIN_G 16
#define PIN_B 15
#define POT_PIN 1
#define BTN_PIN 4

struct Color { const char* name; uint8_t r, g, b; };
const Color PALETTE[] = {
  {"Do", 255, 0, 0}, {"Xanh la", 0, 255, 0}, {"Xanh duong", 0, 0, 255},
  {"Vang", 255, 180, 0}, {"Tim", 160, 0, 255},
  {"Cyan", 0, 255, 255}, {"Trang", 255, 255, 255}
};
const int N_COLORS = sizeof(PALETTE) / sizeof(PALETTE[0]);
const int CUSTOM_MODE = N_COLORS + 1;
int mode = 0; // 0..6: mau co dinh; 7: HSV; 8: mau nhap Serial
uint16_t hue = 0;
uint8_t customR = 255, customG = 255, customB = 255;

// Bo dem nhan 7 ky tu (#RRGGBB) va ky tu ket thuc dong
char inputLine[12];
uint8_t inputLen = 0;
bool tooLong = false;

void setRGB(uint8_t r, uint8_t g, uint8_t b, float bright) {
  ledcWrite(0, (uint8_t)(r * bright));
  ledcWrite(1, (uint8_t)(g * bright));
  ledcWrite(2, (uint8_t)(b * bright));
}

// Chuyen HSV sang RGB (h: 0..359, s=v=1), nhu bai goc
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

// Chuyen 1 ky tu hex thanh gia tri 0..15
int hexDigit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// Xac thuc chuoi truoc khi ap dung mau moi
void applyHexCode(const char* code, int length) {
  if (length != 7 || code[0] != '#') {
    Serial.print("Ma khong hop le! Hay nhap #RRGGBB, vi du #FF8000\r\n");
    return;
  }
  uint8_t rgb[3] = {0, 0, 0};
  for (int i = 0; i < 3; ++i) {
    int hi = hexDigit(code[1 + 2*i]);
    int lo = hexDigit(code[2 + 2*i]);
    if (hi < 0 || lo < 0) {
      Serial.print("Ma khong hop le! Hay nhap #RRGGBB, vi du #FF8000\r\n");
      return;
    }
    rgb[i] = (uint8_t)((hi << 4) | lo);
  }
  customR = rgb[0]; customG = rgb[1]; customB = rgb[2];
  mode = CUSTOM_MODE;
  Serial.printf("Mau tu chon: #%02X%02X%02X (R=%u G=%u B=%u)\r\n",
                customR, customG, customB, customR, customG, customB);
}

void readSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (tooLong) {
        Serial.print("Ma qua dai! Hay nhap dung 7 ky tu #RRGGBB\r\n");
      } else if (inputLen > 0) {
        inputLine[inputLen] = '\0';
        applyHexCode(inputLine, inputLen);
      }
      inputLen = 0;
      tooLong = false;
    } else if (!tooLong) {
      if (inputLen < sizeof(inputLine) - 1) inputLine[inputLen++] = c;
      else tooLong = true;
    }
  }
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
  Serial.print("LAB 06 - MO RONG 1: NHAP MA MAU HEX\r\n");
  Serial.print("Gui #RRGGBB va Enter, vi du #FF8000\r\n");
  Serial.printf("Mau: %s\r\n", PALETTE[0].name);
}

void loop() {
  readSerial();
  // Chong doi nut 50 ms, moi lan nhan chi doi 1 che do
  static int lastRaw = HIGH, stable = HIGH;
  static unsigned long lastChange = 0;
  int raw = digitalRead(BTN_PIN);
  unsigned long now = millis();
  if (raw != lastRaw) { lastRaw = raw; lastChange = now; }
  if (now - lastChange >= 50 && stable != raw) {
    stable = raw;
    if (stable == LOW) {
      mode = (mode == CUSTOM_MODE) ? 0 : (mode + 1) % (N_COLORS + 1); // tu CUSTOM ve DO
      Serial.printf("Mau: %s\r\n", mode < N_COLORS ? PALETTE[mode].name : "Cau vong (HSV)");
    }
  }

  float bright = analogRead(POT_PIN) / 4095.0f;
  if (mode == CUSTOM_MODE) {
    setRGB(customR, customG, customB, bright);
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
