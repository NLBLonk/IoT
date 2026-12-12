/*
 * LAB 19 - Bai mo rong 2: Luu min/max nhiet do, do am trong ngay.
 * DHT22 DATA14 | LCD SDA41/SCL40 | LED17. Khong them linh kien.
 * Lay ngay lich qua NTP, UTC+7. Thong ke trong RAM, reset luc 00:00.
 * Khi chua co gio hop le: van do DHT22, chua ghi thong ke theo ngay.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <WiFi.h>
#include <time.h>
#include <math.h>

constexpr uint8_t DHT_PIN = 14, LED_PIN = 17;
constexpr uint32_t SAMPLE_MS = 2000, PAGE_MS = 3000, WIFI_RETRY_MS = 15000;
constexpr float TEMP_ALARM = 32.0f;
DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);
uint32_t lastRead = 0, lastPage = 0, lastWifiAttempt = 0, lastClock = 0;
float currentT = NAN, currentH = NAN, currentHI = NAN;
float minT = NAN, maxT = NAN, minH = NAN, maxH = NAN;
int statsDay = 0;
uint8_t page = 0;
bool sampleOK = false, haveStats = false, clockReady = false, ntpStarted = false;

void printLine(uint8_t row, const char* text) {
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16; i++) lcd.print(' ');
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16 && text[i]; i++) lcd.print(text[i]);
}

int localDay() {
  time_t now = time(nullptr);
  if (now < 1704067200) return 0; // Chua co gio tu 2024 tro di.
  struct tm local;
  if (!localtime_r(&now, &local)) return 0;
  return (local.tm_year + 1900) * 10000 + (local.tm_mon + 1) * 100 + local.tm_mday;
}

// Goi ca khi loi cam bien de ngay moi khong giu nham min/max ngay cu.
void selectDay(int day) {
  clockReady = day != 0 && (statsDay == 0 || day >= statsDay);
  if (!clockReady || day == statsDay) return;
  statsDay = day; haveStats = false;
  minT = maxT = minH = maxH = NAN;
  Serial.printf("Ngay %04d-%02d-%02d (UTC+7): bat dau thong ke moi.\n", day / 10000, day / 100 % 100, day % 100);
}

void addSample(float c, float h) {
  if (!clockReady || !isfinite(c) || !isfinite(h) || c < -40 || c > 80 || h < 0 || h > 100) return;
  if (!haveStats) {
    minT = maxT = c; minH = maxH = h; haveStats = true;
  } else {
    if (c < minT) minT = c;
    if (c > maxT) maxT = c;
    if (h < minH) minH = h;
    if (h > maxH) maxH = h;
  }
}

void draw() {
  char a[40], b[40];
  if (!sampleOK) { printLine(0, "Loi/cho DHT22"); printLine(1, "Cho lan doc moi"); return; }
  if (page == 0) {
    snprintf(a, sizeof(a), "T:%.1fC H:%.0f%%", currentT, currentH);
    snprintf(b, sizeof(b), "HI:%.1fC %s", currentHI, currentT >= TEMP_ALARM ? "NONG" : "OK");
  } else if (!clockReady) {
    snprintf(a, sizeof(a), "Cho gio NTP..."); snprintf(b, sizeof(b), "Chua luu min/max");
  } else if (!haveStats) {
    snprintf(a, sizeof(a), "Ngay moi UTC+7"); snprintf(b, sizeof(b), "Cho mau hop le");
  } else if (page == 1) {
    snprintf(a, sizeof(a), "Tmin:%.1fC", minT); snprintf(b, sizeof(b), "Tmax:%.1fC", maxT);
  } else {
    snprintf(a, sizeof(a), "Hmin:%.1f%%", minH); snprintf(b, sizeof(b), "Hmax:%.1f%%", maxH);
  }
  printLine(0, a); printLine(1, b);
}

void updateNetwork(uint32_t now) {
  if (WiFi.status() == WL_CONNECTED) {
    // Chi khoi dong SNTP sau khi giao dien mang da san sang.
    if (!ntpStarted) {
      configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");
      ntpStarted = true; Serial.println("WiFi OK; dang dong bo NTP (UTC+7)...");
    }
  } else if (uint32_t(now - lastWifiAttempt) >= WIFI_RETRY_MS) {
    lastWifiAttempt = now; WiFi.reconnect();
    Serial.println("Dang thu ket noi lai Wokwi-GUEST...");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT); digitalWrite(LED_PIN, LOW);
  Wire.begin(41, 40); lcd.init(); lcd.backlight(); dht.begin();
  printLine(0, "LAB19: MIN/MAX"); printLine(1, "Doi DHT22 2 s...");
  WiFi.mode(WIFI_STA); WiFi.begin("Wokwi-GUEST", "", 6);
  lastRead = lastPage = lastWifiAttempt = millis();
  Serial.println("Min/max ngay UTC+7, luu RAM; khoi dong lai se mat thong ke.");
}

void loop() {
  uint32_t now = millis(); updateNetwork(now);
  if (uint32_t(now - lastClock) >= 1000) {
    lastClock = now;
    int previousDay = statsDay; bool wasReady = clockReady;
    selectDay(ntpStarted ? localDay() : 0);
    if (previousDay != statsDay || wasReady != clockReady) draw();
  }
  if (uint32_t(now - lastRead) >= SAMPLE_MS) {
    lastRead = now;
    float h = dht.readHumidity(), c = dht.readTemperature();
    sampleOK = isfinite(c) && isfinite(h) && c >= -40 && c <= 80 && h >= 0 && h <= 100;
    // Lay ngay gan thoi diem doc nhat, khong dua mau cu sang ngay moi.
    selectDay(ntpStarted ? localDay() : 0);
    if (!sampleOK) Serial.println("Loi DHT22; khong cap nhat min/max, giu LED.");
    else {
      currentT = c; currentH = h; currentHI = dht.computeHeatIndex(c, h, false);
      digitalWrite(LED_PIN, c >= TEMP_ALARM); addSample(c, h);
      Serial.printf("T=%.1f C | H=%.1f %% | HI=%.1f C", c, h, currentHI);
      if (clockReady && haveStats) Serial.printf(" | %08d UTC+7 | Tmin=%.1f Tmax=%.1f | Hmin=%.1f Hmax=%.1f\n", statsDay, minT, maxT, minH, maxH);
      else Serial.println(" | Chua co ngay hop le; chua thong ke.");
    }
    draw();
  }
  if (uint32_t(now - lastPage) >= PAGE_MS) {
    lastPage = now; page = (page + 1) % 3; draw();
  }
}
