/*
 * LAB 15 - BAI TAP MO RONG 3: DIEU CHINH DO SANG TM1637 BANG BIEN TRO
 * ESP32-S3-DevKitC-1 | TM1637 CLK GPIO6, DIO GPIO7
 * START GPIO4, RESET GPIO5, BUZZER GPIO18: giu nguyen mach goc.
 * Bien tro them: SIG GPIO1 (ADC1), VCC 3V3, GND GND.
 * ADC 12-bit 0..4095 => TM1637 brightness 0..7.
 * Brightness 0 la thap nhat (khong phai tat man hinh).
 */
#include <Arduino.h>
#include <TM1637Display.h>

#define CLK_PIN 6
#define DIO_PIN 7
#define BTN_SS  4
#define BTN_RST 5
#define BUZZER  18
#define POT_PIN 1

TM1637Display disp(CLK_PIN, DIO_PIN);

bool running = false;
unsigned long startMs = 0, accumMs = 0;
int mode = 0;
int brightness = -1;

unsigned long elapsed() {
  return accumMs + (running ? millis() - startMs : 0UL);
}

bool edge(int pin, int &last, unsigned long &t) {
  int r = digitalRead(pin);
  if (r != last && millis() - t > 40UL) {
    t = millis(); last = r; return r == LOW;
  }
  return false;
}

void updateBrightness() {
  static unsigned long lastRead = 0;
  if (millis() - lastRead < 100UL) return;
  lastRead = millis();
  int raw = analogRead(POT_PIN);
  int level = static_cast<int>((static_cast<unsigned long>(raw) * 8UL) / 4096UL);
  level = constrain(level, 0, 7);
  if (level != brightness) {
    brightness = level;
    disp.setBrightness(static_cast<uint8_t>(brightness), true);
    Serial.printf("ADC=%4d | TM1637 brightness=%d/7\r\n", raw, brightness);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_SS, INPUT_PULLUP);
  pinMode(BTN_RST, INPUT_PULLUP);
  pinMode(POT_PIN, INPUT);
  analogReadResolution(12);
  disp.setBrightness(5);
  disp.showNumberDecEx(0, 0x40, true);
  Serial.print("LAB 15 - MO RONG 3: BIEN TRO CHINH DO SANG\r\n");
  Serial.print("Xoay POT GPIO1 de doi do sang TM1637 tu 0 den 7\r\n");
}

void loop() {
  static int l1 = HIGH, l2 = HIGH;
  static unsigned long t1 = 0, t2 = 0, pressT = 0;

  updateBrightness();

  if (edge(BTN_SS, l1, t1)) {
    if (running) { accumMs += millis() - startMs; running = false; }
    else { startMs = millis(); running = true; }
    tone(BUZZER, running ? 1200 : 800, 60);
    Serial.printf("%s tai %.2f s\r\n", running ? "START" : "STOP", elapsed() / 1000.0);
  }
  if (edge(BTN_RST, l2, t2)) pressT = millis();
  if (l2 == LOW && pressT && millis() - pressT > 1000UL) {
    mode = !mode; pressT = 0;
    Serial.printf("Che do %d\r\n", mode);
  }
  if (l2 == HIGH && pressT) {
    running = false; accumMs = 0; pressT = 0;
    Serial.print("RESET\r\n");
  }

  static unsigned long td = 0;
  if (millis() - td < 30UL) return;
  td = millis();
  unsigned long e = elapsed();
  if (mode == 0) {
    unsigned long s = e / 1000UL;
    int v = (s / 60UL % 100UL) * 100UL + s % 60UL;
    bool colon = running ? (e % 1000UL < 500UL) : true;
    disp.showNumberDecEx(v, colon ? 0x40 : 0, true);
  } else {
    int v = (e / 10UL) % 10000UL;
    disp.showNumberDecEx(v, 0x40, true);
  }
}
