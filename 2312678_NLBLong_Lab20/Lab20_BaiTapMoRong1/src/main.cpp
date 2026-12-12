/*
 * LAB 20 - Bai mo rong 1: So sanh NTC (trung binh 16 mau) va DHT22 trong cung luot 2 s.
 * Them DHT22 DATA14, VCC3V3, GND; giu NTC2, RESET4, OLED41/40.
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

#include <DHT.h>
constexpr uint8_t DHT_PIN = 14;
constexpr uint32_t SAMPLE_MS = 2000;
DHT dht(DHT_PIN, DHT22);
uint32_t lastSample = 0;
float ntcT = NAN, dhtT = NAN, dhtH = NAN, tMin = NAN, tMax = NAN;
bool ntcOK = false, dhtOK = false;

void draw() {
  if (!oledReady) return;
  oled.clearDisplay(); oled.setTextSize(1); oled.setCursor(0, 0); oled.print("NTC vs DHT22");
  oled.setCursor(0, 12);
  if (ntcOK) oled.printf("NTC: %.2f C", ntcT); else oled.print("NTC: LOI ADC");
  oled.setCursor(0, 24);
  if (dhtOK) oled.printf("DHT: %.2f C", dhtT); else oled.print("DHT: N/A");
  oled.setCursor(0, 36);
  if (ntcOK && dhtOK) oled.printf("dT(N-D): %+.2f", ntcT - dhtT); else oled.print("dT: N/A");
  oled.setCursor(0, 48);
  if (isfinite(tMin)) oled.printf("m:%.1f M:%.1f", tMin, tMax); else oled.print("Min/max: N/A");
  oled.setCursor(0, 56); oled.print("RESET: min/max");
  if (ntcOK) thermometer(ntcT);
  oled.display();
}

void setup() {
  initHardware("LAB20: NTC + DHT"); dht.begin();
  lastSample = millis();
  Serial.println("Dat cung nhiet do cho NTC va DHT22; dT = NTC - DHT, khong phai sai so tuyet doi.");
}

void loop() {
  uint32_t now = millis();
  if (resetPressed(now)) { tMin = tMax = NAN; Serial.println("Da xoa min/max NTC."); draw(); }
  if (uint32_t(now - lastSample) < SAMPLE_MS) return;
  lastSample = now;
  // Moi cap so do duoc lay trong cung luot, cach nhau toi thieu 2 giay.
  AdcBatch batch = readBatch(); ntcT = batch.valid ? betaCelsius(batch.mean) : NAN;
  // Doc bang thu vien Adafruit DHT nhu Lab 19; hai gia tri dung chung mot mau.
  dhtH = dht.readHumidity();
  dhtT = dht.readTemperature();
  ntcOK = isfinite(ntcT);
  dhtOK = isfinite(dhtT) && isfinite(dhtH) && dhtT >= -40 && dhtT <= 80 && dhtH >= 0 && dhtH <= 100;
  if (ntcOK) {
    if (!isfinite(tMin) || ntcT < tMin) tMin = ntcT;
    if (!isfinite(tMax) || ntcT > tMax) tMax = ntcT;
    Serial.printf("NTC=%.3f C | ", ntcT);
  } else Serial.printf("NTC=LOI ADC | ");
  if (dhtOK) Serial.printf("DHT22=%.3f C | H=%.1f %% | ", dhtT, dhtH);
  else Serial.print("DHT22=LOI DOC (NaN hoac ngoai mien do) | ");
  if (ntcOK && dhtOK) Serial.printf("dT(NTC-DHT)=%+.3f C\n", ntcT - dhtT);
  else Serial.println("dT=N/A (khong dung mau cu thay mau loi)");
  draw();
}
