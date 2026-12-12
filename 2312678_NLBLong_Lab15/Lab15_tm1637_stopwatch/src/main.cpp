/*
 * LAB 15 - Đồng hồ bấm giờ trên LED 7 đoạn TM1637
 * TM1637: CLK GPIO6, DIO GPIO7. BTN1 GPIO4: Start/Stop, BTN2 GPIO5: Reset (giữ 1s: đổi chế độ)
 * Chế độ 0: bấm giờ mm:ss  | Chế độ 1: hiển thị giây.phần trăm (ss.cc)
 */
#include <Arduino.h>
#include <TM1637Display.h>

#define CLK_PIN 6
#define DIO_PIN 7
#define BTN_SS  4
#define BTN_RST 5
#define BUZZER  18
TM1637Display disp(CLK_PIN, DIO_PIN);

bool running = false;
unsigned long startMs = 0, accumMs = 0;
int mode = 0;

unsigned long elapsed() { return accumMs + (running ? millis() - startMs : 0); }

bool edge(int pin, int& last, unsigned long& t) {
  int r = digitalRead(pin);
  if (r != last && millis() - t > 40) { t = millis(); last = r; return r == LOW; }
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_SS, INPUT_PULLUP); pinMode(BTN_RST, INPUT_PULLUP);
  disp.setBrightness(5);
  disp.showNumberDecEx(0, 0b01000000, true);
  Serial.println("LAB 15 - BTN1 start/stop, BTN2 reset, giu BTN2 1s doi che do");
}

void loop() {
  static int l1 = HIGH, l2 = HIGH; static unsigned long t1 = 0, t2 = 0, pressT = 0;
  if (edge(BTN_SS, l1, t1)) {
    if (running) { accumMs += millis() - startMs; running = false; }
    else { startMs = millis(); running = true; }
    tone(BUZZER, running ? 1200 : 800, 60);
    Serial.printf("%s tai %.2f s\n", running ? "START" : "STOP", elapsed() / 1000.0);
  }
  if (edge(BTN_RST, l2, t2)) pressT = millis();
  if (l2 == LOW && pressT && millis() - pressT > 1000) { mode = !mode; pressT = 0; Serial.printf("Che do %d\n", mode); }
  if (l2 == HIGH && pressT) { running = false; accumMs = 0; pressT = 0; Serial.println("RESET"); }

  static unsigned long td = 0;
  if (millis() - td < 30) return;
  td = millis();
  unsigned long e = elapsed();
  if (mode == 0) {
    unsigned long s = e / 1000;
    int v = (s / 60 % 100) * 100 + s % 60;
    bool colon = running ? (e % 1000 < 500) : true;    // dấu ':' nhấp nháy khi chạy
    disp.showNumberDecEx(v, colon ? 0b01000000 : 0, true);
  } else {
    int v = (e / 10) % 10000;                          // ss.cc
    disp.showNumberDecEx(v, 0b01000000, true);
  }
}
