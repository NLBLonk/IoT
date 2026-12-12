/*
 * LAB 15 - BAI TAP MO RONG 2: LUU 5 LAN DO (LAP) GAN NHAT
 * ESP32-S3-DevKitC-1 | CLK 6, DIO 7 | START 4, RESET 5, BUZZER 18
 * Giu nguyen START/STOP, RESET ngan, RESET giu 1 giay cua bai goc.
 * Khi dang chay: nhap 'L' + Enter qua Serial de ghi mot lap.
 * Nhap 'P' + Enter de in 5 lap gan nhat; nhap 'C' de xoa lich su.
 * Mang vong chua 5 lap (luu trong RAM, mat khi reset board).
 */
#include <Arduino.h>
#include <TM1637Display.h>

#define CLK_PIN 6
#define DIO_PIN 7
#define BTN_SS  4
#define BTN_RST 5
#define BUZZER  18
#define MAX_LAPS 5

TM1637Display disp(CLK_PIN, DIO_PIN);

bool running = false;
unsigned long startMs = 0, accumMs = 0;
int mode = 0;

struct Lap {
  unsigned long number;
  unsigned long elapsedMs;
  unsigned long splitMs;
};
Lap laps[MAX_LAPS] = {};
uint8_t nextLap = 0, lapCount = 0;
unsigned long totalLapNumber = 0, previousLapMs = 0;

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

void printLaps() {
  Serial.printf("--- %u LAP GAN NHAT ---\r\n", lapCount);
  if (lapCount == 0) {
    Serial.print("Chua co lan do nao.\r\n");
    return;
  }
  uint8_t first = (nextLap + MAX_LAPS - lapCount) % MAX_LAPS;
  for (uint8_t i = 0; i < lapCount; ++i) {
    const Lap &item = laps[(first + i) % MAX_LAPS];
    Serial.printf("Lap #%lu: moc %.2f s | doan %.2f s\r\n",
                  item.number, item.elapsedMs / 1000.0,
                  item.splitMs / 1000.0);
  }
}

void recordLap() {
  if (!running) {
    Serial.print("Phai START dong ho truoc khi ghi LAP.\r\n");
    return;
  }
  unsigned long nowMs = elapsed();
  Lap item = {++totalLapNumber, nowMs, nowMs - previousLapMs};
  previousLapMs = nowMs;
  laps[nextLap] = item;
  nextLap = (nextLap + 1) % MAX_LAPS;
  if (lapCount < MAX_LAPS) ++lapCount;
  Serial.printf("DA LUU Lap #%lu (%0.2f s)\r\n",
                item.number, item.elapsedMs / 1000.0);
  printLaps();
}

void processSerial() {
  while (Serial.available() > 0) {
    char command = static_cast<char>(Serial.read());
    if (command == 'L' || command == 'l') recordLap();
    else if (command == 'P' || command == 'p') printLaps();
    else if (command == 'C' || command == 'c') {
      lapCount = 0;
      nextLap = 0;
      totalLapNumber = 0;
      previousLapMs = elapsed();
      Serial.print("Da xoa lich su LAP.\r\n");
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_SS, INPUT_PULLUP);
  pinMode(BTN_RST, INPUT_PULLUP);
  disp.setBrightness(5);
  disp.showNumberDecEx(0, 0x40, true);
  Serial.print("LAB 15 - MO RONG 2: LUU 5 LAP GAN NHAT\r\n");
  Serial.print("Bat dong ho, nhap L: luu LAP | P: xem | C: xoa.\r\n");
}

void loop() {
  static int l1 = HIGH, l2 = HIGH;
  static unsigned long t1 = 0, t2 = 0, pressT = 0;

  processSerial();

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
    running = false;
    accumMs = 0;
    pressT = 0;
    previousLapMs = 0;
    Serial.print("RESET (lich su 5 LAP van duoc giu)\r\n");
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
