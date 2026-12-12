/*
 * LAB 17 - BAI TAP MO RONG 3: DONG HO KIM RGB TREN NEO PIXEL
 * ESP32-S3: ring 16 LED GPIO38, FX GPIO4, bien tro toc do GPIO1.
 * Kim gio do, phut xanh la, giay xanh duong; gio Viet Nam (UTC+7).
 * Co the thu NTP qua Wokwi-GUEST; dat gio bang "TIME HH:MM:SS" neu offline.
 * Bam FX 5 lan tu Rainbow de den "Dong ho NTP H/M/S".
 */
/*
 * LAB 17 - Vòng LED NeoPixel (WS2812) 16 điểm: hiệu ứng ánh sáng
 * DIN GPIO38. Nút GPIO4: đổi hiệu ứng. Biến trở GPIO1: tốc độ.
 */
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

#define RING_PIN 38
#define NUM_PIX  16
#define BTN_PIN  4
#define POT_PIN  1

Adafruit_NeoPixel ring(NUM_PIX, RING_PIN, NEO_GRB + NEO_KHZ800);
int effect = 0; const int N_EFFECTS = 6;
const char* NAMES[] = {"Rainbow", "Comet", "Color wipe", "Theater chase", "Dong ho giay", "Dong ho NTP H/M/S"};
uint32_t frame = 0;

// Dong ho gio Viet Nam (UTC+7) tu NTP, hoac dat qua Serial neu mat mang.
const char* WIFI_SSID = "Wokwi-GUEST";
bool ntpConfigured = false;
bool manualClock = false;
unsigned long manualStartMs = 0;
uint32_t manualStartSec = 0;
char serialLine[32] = {0};
uint8_t serialPos = 0;

void handleTimeLine(const char* line) {
  int h, m, s;
  char extra;
  // Dinh dang chinh xac: TIME HH:MM:SS
  if (sscanf(line, "TIME %d:%d:%d %c", &h, &m, &s, &extra) == 3 &&
      h >= 0 && h < 24 && m >= 0 && m < 60 && s >= 0 && s < 60) {
    manualStartSec = (uint32_t)h * 3600UL + (uint32_t)m * 60UL + s;
    manualStartMs = millis();
    manualClock = true;
    Serial.printf("Da dat gio thu cong: %02d:%02d:%02d\r\n", h, m, s);
  } else if (strcmp(line, "NTP") == 0) {
    manualClock = false;
    Serial.print("Chuyen ve dong ho NTP (can ket noi WiFi)\r\n");
  } else {
    Serial.print("Lenh: TIME HH:MM:SS hoac NTP\r\n");
  }
}

void readClockSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (serialPos > 0) {
        serialLine[serialPos] = '\0';
        handleTimeLine(serialLine);
        serialPos = 0;
      }
    } else if (serialPos < sizeof(serialLine) - 1) {
      serialLine[serialPos++] = c;
    } else {
      serialPos = 0;
      Serial.print("Lenh qua dai, vui long nhap lai\r\n");
    }
  }
}

// Chi thuc hien ket noi/dong bo khi mang san sang, khong block animation.
void serviceNTP() {
  static unsigned long lastRetry = 0;
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpConfigured) {
      configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");
      ntpConfigured = true;
      Serial.print("Da ket noi WiFi, dang dong bo gio UTC+7...\r\n");
    }
  } else if (millis() - lastRetry >= 15000) {
    lastRetry = millis();
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, "", 6);
    ntpConfigured = false;
    Serial.print("Thu ket noi lai Wokwi-GUEST...\r\n");
  }
}

bool getClock(int& h, int& m, int& s) {
  if (manualClock) {
    uint32_t secToday = (manualStartSec + (millis() - manualStartMs) / 1000UL) % 86400UL;
    h = secToday / 3600UL;
    m = (secToday % 3600UL) / 60UL;
    s = secToday % 60UL;
    return true;
  }
  time_t now = time(nullptr);
  if (!ntpConfigured || now < (time_t)1700000000) return false;
  struct tm local;
  if (localtime_r(&now, &local) == nullptr) return false;
  h = local.tm_hour;
  m = local.tm_min;
  s = local.tm_sec;
  return true;
}

// Chong mau khi kim gio, phut, giay cung trung 1 LED.
void addHand(int pixel, uint8_t red, uint8_t green, uint8_t blue) {
  uint32_t c = ring.getPixelColor(pixel);
  uint8_t r = (uint8_t)min(255, (int)((c >> 16) & 255) + red);
  uint8_t g = (uint8_t)min(255, (int)((c >> 8) & 255) + green);
  uint8_t b = (uint8_t)min(255, (int)(c & 255) + blue);
  ring.setPixelColor(pixel, ring.Color(r, g, b));
}

void renderClock() {
  int h, m, s;
  ring.clear();
  if (!getClock(h, m, s)) {
    // Chua co thoi gian: LED 0 tim nhap nhay, KHONG gia vo la gio thuc.
    if ((millis() / 500) % 2 == 0)
      ring.setPixelColor(0, ring.Color(60, 0, 75));
    static unsigned long warningTime = 0;
    if (millis() - warningTime >= 5000) {
      warningTime = millis();
      Serial.print("Chua co gio NTP. Thu: TIME 08:30:00\r\n");
    }
    return;
  }
  int hourPixel = (((h % 12) * 60 + m) * NUM_PIX) / 720;
  int minutePixel = ((m * 60 + s) * NUM_PIX) / 3600;
  int secondPixel = (s * NUM_PIX) / 60;
  addHand(hourPixel, 230, 0, 0);  // do: kim gio
  addHand(minutePixel, 0, 230, 0); // xanh la: kim phut
  addHand(secondPixel, 0, 0, 230); // xanh duong: kim giay

  static unsigned long printTime = 0;
  if (millis() - printTime >= 1000) {
    printTime = millis();
    Serial.printf("%s %02d:%02d:%02d | H=%d M=%d S=%d\r\n",
                  manualClock ? "MANUAL" : "NTP", h, m, s,
                  hourPixel, minutePixel, secondPixel);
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
    case 5: renderClock(); break;
  }
  ring.show();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  ring.begin(); ring.setBrightness(120); ring.show();
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, "", 6);
  Serial.printf("Hieu ung: %s\r\n", NAMES[effect]);
  Serial.print("Dong ho: UTC+7. Serial: TIME 08:30:00 | NTP\r\n");
}

void loop() {
  readClockSerial();
  serviceNTP();
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) {
    tb = millis(); last = b;
    if (b == LOW) { effect = (effect + 1) % N_EFFECTS; frame = 0; Serial.printf("Hieu ung: %s\r\n", NAMES[effect]); }
  }
  // Chuyen kim dong ho moi 100 ms; 5 hieu ung cu van do bien tro dieu khien.
  int period = effect == 5 ? 100 : map(analogRead(POT_PIN), 0, 4095, 10, 200);
  static unsigned long t = 0;
  if (millis() - t >= (unsigned long)period) { t = millis(); frame++; render(); }
}
