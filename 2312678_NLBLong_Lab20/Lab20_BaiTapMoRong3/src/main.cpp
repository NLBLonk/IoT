/*
 * LAB 20 - Bai mo rong 3: Do sai so RAW va AVG16 so voi nhiet do chuan REF.
 * NTC2, RESET4, OLED41/40; khong tao nhieu hoac ket qua gia.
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

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
constexpr uint32_t SAMPLE_MS = 500, PAGE_MS = 4000;
uint32_t lastSample = 0, lastPage = 0;
float rawT = NAN, filteredT = NAN, referenceC = 25.0f;
bool metricPage = false;
char input[48]; uint8_t inputLength = 0; bool inputOverflow = false;

struct ErrorStats {
  uint32_t n = 0;
  double mean = 0, m2 = 0, sumAbs = 0, sumSq = 0;
  void add(double error) {
    n++;
    double delta = error - mean;
    mean += delta / n; m2 += delta * (error - mean);
    sumAbs += fabs(error); sumSq += error * error;
  }
  double mae() const { return n ? sumAbs / n : NAN; }
  double rmse() const { return n ? sqrt(sumSq / n) : NAN; }
  double sd() const { return n ? sqrt(m2 > 0 ? m2 / n : 0) : NAN; }
};
ErrorStats rawStats, filteredStats;

void clearStats() { rawStats = ErrorStats{}; filteredStats = ErrorStats{}; }

void draw() {
  if (!oledReady) return;
  oled.clearDisplay(); oled.setTextSize(1); oled.setCursor(0, 0);
  if (!metricPage) {
    oled.print("RAW vs AVG(16)");
    oled.setCursor(0, 14);
    if (isfinite(rawT)) oled.printf("Raw: %.2f C", rawT); else oled.print("Raw: N/A");
    oled.setCursor(0, 26);
    if (isfinite(filteredT)) oled.printf("Avg: %.2f C", filteredT); else oled.print("Avg: N/A");
    oled.setCursor(0, 40); oled.printf("Ref: %.2f C", referenceC);
    thermometer(filteredT);
  } else {
    oled.printf("Error R/F (C)");
    oled.setCursor(0, 12); oled.printf("Bias %.3f/%.3f", rawStats.n ? rawStats.mean : NAN, filteredStats.n ? filteredStats.mean : NAN);
    oled.setCursor(0, 23); oled.printf("MAE  %.3f/%.3f", rawStats.mae(), filteredStats.mae());
    oled.setCursor(0, 34); oled.printf("RMS  %.3f/%.3f", rawStats.rmse(), filteredStats.rmse());
    oled.setCursor(0, 45); oled.printf("SD   %.3f/%.3f", rawStats.sd(), filteredStats.sd());
  }
  oled.setCursor(0, 56); oled.printf("N:%lu RESET:xoa", (unsigned long)rawStats.n); oled.display();
}

// Nhiet do chuan do NGUOI DUNG dat cung gia tri voi slider NTC.
// Lenh Serial: REF 25, REF 50, RESET (ket thuc bang Enter).
bool handleCommand(const char* command) {
  if (strcmp(command, "RESET") == 0) {
    clearStats(); Serial.println("Da xoa thong ke; giu nguyen REF."); return true;
  }
  if (strncmp(command, "REF ", 4) != 0) return false;
  char* end = nullptr;
  float value = strtof(command + 4, &end);
  if (end == command + 4) return false;
  while (*end && isspace((unsigned char)*end)) end++;
  if (*end || !isfinite(value) || value < -55 || value > 125) return false;
  referenceC = value; clearStats();
  Serial.printf("REF=%.3f C; thong ke moi. Hay dat slider NTC cung nhiet do nay.\n", referenceC);
  return true;
}

void updateSerial() {
  // Gioi han so byte moi vong, khong chan viec doc nut va cam bien.
  for (uint8_t i = 0; i < 32 && Serial.available(); i++) {
    char ch = char(Serial.read());
    if (ch == '\n' || ch == '\r') {
      input[inputLength] = '\0';
      if (inputOverflow || (inputLength && !handleCommand(input))) Serial.println("Lenh sai. Dung REF <nhiet do -55..125> hoac RESET.");
      inputLength = 0; inputOverflow = false; draw();
    } else if (!inputOverflow) {
      if (inputLength < sizeof(input) - 1) input[inputLength++] = ch;
      else inputOverflow = true;
    }
  }
}

void setup() {
  initHardware("LAB20: FILTER ERR"); lastSample = lastPage = millis();
  Serial.println("NTC ban dau=25 C, REF=25 C. Moi 500 ms: RAW la mau dau trong 16 mau, AVG la trung binh ADC 16 mau.");
  Serial.println("Dat slider on dinh, gui REF <nhiet do> va doi >=20 cap mau. RESET xoa thong ke.");
  Serial.println("Khong them nhieu gia. Khi ADC Wokwi on dinh, RAW va AVG co the giong nhau.");
}

void loop() {
  uint32_t now = millis(); updateSerial();
  if (resetPressed(now)) { clearStats(); Serial.println("RESET: da xoa thong ke sai so."); draw(); }
  if (uint32_t(now - lastSample) >= SAMPLE_MS) {
    lastSample = now;
    AdcBatch batch = readBatch();
    rawT = batch.valid ? betaCelsius(batch.raw) : NAN;
    filteredT = batch.valid ? betaCelsius(batch.mean) : NAN;
    if (isfinite(rawT) && isfinite(filteredT)) {
      if (rawStats.n == UINT32_MAX) { clearStats(); Serial.println("Bo dem day; bat dau thong ke moi."); }
      double rawError = double(rawT) - referenceC, filteredError = double(filteredT) - referenceC;
      rawStats.add(rawError); filteredStats.add(filteredError);
      Serial.printf("N=%lu | REF=%.3f | RAW=%.3f | AVG16=%.3f | eR=%+.3f | eF=%+.3f C\n", (unsigned long)rawStats.n, referenceC, rawT, filteredT, rawError, filteredError);
      Serial.printf("Bias(R/F)=%+.4f/%+.4f | MAE=%.4f/%.4f | RMSE=%.4f/%.4f | SD=%.4f/%.4f C\n", rawStats.mean, filteredStats.mean, rawStats.mae(), filteredStats.mae(), rawStats.rmse(), filteredStats.rmse(), rawStats.sd(), filteredStats.sd());
    } else Serial.println("LOI ADC NTC: khong ghi cap mau nay vao thong ke.");
    draw();
  }
  if (uint32_t(now - lastPage) >= PAGE_MS) { lastPage = now; metricPage = !metricPage; draw(); }
}
