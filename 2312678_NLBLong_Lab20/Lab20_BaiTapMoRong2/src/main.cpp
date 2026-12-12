/*
 * LAB 20 - Bai mo rong 2: Dung phuong trinh Steinhart-Hart 3 he so tham khao TI.
 * NTC2, RESET4, OLED SDA41/SCL40; he so chua hieu chuan cho Wokwi.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

constexpr uint8_t NTC_PIN = 2, BTN_PIN = 4;
constexpr uint8_t FILTER_SIZE = 16;
constexpr float ADC_MAX = 4095.0f, R_FIXED = 10000.0f, BETA = 3950.0f;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledReady = false, lastButton = HIGH, stableButton = HIGH;
uint32_t buttonChanged = 0;

struct AdcBatch { float raw, mean; bool valid; };
AdcBatch readBatch() {
  uint32_t sum = 0; int first = 0; bool valid = true;
  for (uint8_t i = 0; i < FILTER_SIZE; i++) {
    int a = analogRead(NTC_PIN);
    if (i == 0) first = a;
    if (a <= 0 || a >= ADC_MAX) valid = false;
    if (a >= 0 && a <= ADC_MAX) sum += a;
  }
  return {float(first), sum / float(FILTER_SIZE), valid};
}

float resistance(float adc) {
  if (!isfinite(adc) || adc <= 0 || adc >= ADC_MAX) return NAN;
  return R_FIXED * adc / (ADC_MAX - adc);
}

float betaCelsius(float adc) {
  float r = resistance(adc);
  if (!isfinite(r) || r <= 0) return NAN;
  return 1.0f / (logf(r / 10000.0f) / BETA + 1.0f / 298.15f) - 273.15f;
}

// Chi tra ve mot su kien moi lan nhan, chong doi 40 ms.
bool resetPressed(uint32_t now) {
  bool raw = digitalRead(BTN_PIN);
  if (raw != lastButton) { lastButton = raw; buttonChanged = now; }
  if (raw != stableButton && uint32_t(now - buttonChanged) >= 40) {
    stableButton = raw;
    return stableButton == LOW;
  }
  return false;
}

void initHardware(const char* title) {
  Serial.begin(115200); analogReadResolution(12);
  pinMode(BTN_PIN, INPUT_PULLUP);
  stableButton = lastButton = digitalRead(BTN_PIN); buttonChanged = millis();
  Wire.begin(41, 40);
  oledReady = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!oledReady) { Serial.println("LOI OLED; van do va in Serial."); return; }
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
  oled.setCursor(0, 0); oled.print(title);
  oled.setCursor(0, 16); oled.print("Dang cho mau..."); oled.display();
}

void thermometer(float c) {
  if (!isfinite(c)) return;
  float level = (c + 24.0f) * 44.0f / 104.0f;
  if (level < 0) level = 0;
  if (level > 44) level = 44;
  int h = lroundf(level);
  oled.drawRoundRect(114, 8, 10, 46, 4, SSD1306_WHITE);
  oled.fillRect(116, 52 - h, 6, h, SSD1306_WHITE);
}

constexpr uint32_t SAMPLE_MS = 500;
// He so THAM KHAO tu TI-Innovator, khong phai hieu chuan NTC Wokwi B3950.
// Nguon: education.ti.com, lenh CALIBRATE TEMPERATURE (C3=A, C2=B, C1=C).
constexpr double SH_A = 1.129148e-3, SH_B = 2.34125e-4, SH_C = 8.76741e-8;
uint32_t lastSample = 0;
float shT = NAN, betaT = NAN, tMin = NAN, tMax = NAN;

float steinhartCelsius(float adc) {
  double r = resistance(adc);
  if (!isfinite(r) || r <= 0) return NAN;
  double l = log(r);
  double inverseT = SH_A + SH_B * l + SH_C * l * l * l;
  if (!isfinite(inverseT) || inverseT <= 0) return NAN;
  return float(1.0 / inverseT - 273.15); // Kelvin -> Celsius.
}

void draw() {
  if (!oledReady) return;
  oled.clearDisplay(); oled.setTextSize(1); oled.setCursor(0, 0); oled.print("Steinhart-Hart");
  if (isfinite(shT) && isfinite(betaT)) {
    oled.setCursor(0, 12); oled.printf("SH: %.2f C", shT);
    oled.setCursor(0, 24); oled.printf("Beta: %.2f C", betaT);
    oled.setCursor(0, 36); oled.printf("dT: %+.3f C", shT - betaT);
    oled.setCursor(0, 48);
    if (isfinite(tMin)) oled.printf("m:%.1f M:%.1f", tMin, tMax); else oled.print("Min/max: N/A");
    thermometer(shT);
  } else { oled.setCursor(0, 18); oled.print("LOI ADC NTC"); }
  oled.setCursor(0, 56); oled.print("TI coeff: DEMO"); oled.display();
}

void setup() {
  initHardware("LAB20: SH 3 COEFF"); lastSample = millis();
  Serial.println("SH demo: A=1.129148e-3 B=2.34125e-4 C=8.76741e-8 (R don vi ohm).");
  Serial.println("He so TI tham khao; de bai chi cho Beta 3950, chua co A/B/C hieu chuan rieng.");
}

void loop() {
  uint32_t now = millis();
  if (resetPressed(now)) { tMin = tMax = NAN; Serial.println("Da xoa min/max SH."); draw(); }
  if (uint32_t(now - lastSample) < SAMPLE_MS) return;
  lastSample = now;
  AdcBatch batch = readBatch();
  shT = batch.valid ? steinhartCelsius(batch.mean) : NAN;
  betaT = batch.valid ? betaCelsius(batch.mean) : NAN;
  if (isfinite(shT) && isfinite(betaT)) {
    if (!isfinite(tMin) || shT < tMin) tMin = shT;
    if (!isfinite(tMax) || shT > tMax) tMax = shT;
    Serial.printf("ADC16=%.3f | R=%.2f ohm | SH=%.3f C | Beta=%.3f C | dT=%+.3f C\n", batch.mean, resistance(batch.mean), shT, betaT, shT - betaT);
  } else Serial.println("LOI ADC NTC: mau 0/4095 hoac ngoai mien; khong cap nhat min/max.");
  draw();
}
