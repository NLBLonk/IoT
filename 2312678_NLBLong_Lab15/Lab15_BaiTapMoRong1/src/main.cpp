/*
 * LAB 15 - BAI TAP MO RONG 1: HEN GIO DEM NGUOC + BUZZER
 * ESP32-S3-DevKitC-1 | TM1637 CLK 6, DIO 7 | Buzzer 18
 * START GPIO4, RESET GPIO5: INPUT_PULLUP, noi nut xuong GND.
 *
 * START ngan: Start/Stop. Giu START >= 1s khi dang dung:
 *   chuyen STOPWATCH <-> TIMER (mac dinh TIMER 30 giay).
 * TIMER dang dung: RESET ngan tang 10 giay (10s...10 phut).
 * TIMER dang chay: RESET ngan dung va khoi tao lai thoi gian.
 * RESET giu >= 1s: doi kieu hien thi mm:ss <-> ss.cc.
 * Khi TIMER ve 0, buzzer bao va tu dung, khong lap lai.
 * Chi su dung millis(), khong su dung delay().
 */
#include <Arduino.h>
#include <TM1637Display.h>

#define CLK_PIN 6
#define DIO_PIN 7
#define BTN_SS  4
#define BTN_RST 5
#define BUZZER  18

TM1637Display disp(CLK_PIN, DIO_PIN);

struct Button {
  uint8_t pin;
  int raw, stable;
  unsigned long changedAt, downAt, heldMs;
  bool released;
  explicit Button(uint8_t p)
      : pin(p), raw(HIGH), stable(HIGH), changedAt(0),
        downAt(0), heldMs(0), released(false) {}
  void update(unsigned long now) {
    released = false;
    int r = digitalRead(pin);
    if (r != raw) { raw = r; changedAt = now; }
    if (r != stable && now - changedAt >= 40UL) {
      stable = r;
      if (stable == LOW) downAt = now;
      else { heldMs = now - downAt; released = true; }
    }
  }
};

Button startButton(BTN_SS), resetButton(BTN_RST);
bool running = false, countdown = false;
unsigned long startMs = 0, accumMs = 0;
unsigned long presetMs = 30000UL; // 30s ban dau
int mode = 0; // 0: mm:ss, 1: ss.cc

unsigned long elapsedMs(unsigned long now) {
  return accumMs + (running ? now - startMs : 0UL);
}

void startOrStop(unsigned long now) {
  if (running) {
    accumMs = elapsedMs(now);
    running = false;
  } else {
    if (countdown && accumMs >= presetMs) accumMs = 0;
    startMs = now;
    running = true;
  }
  tone(BUZZER, running ? 1200 : 800, 60);
  Serial.printf("%s | %s\r\n", running ? "START" : "STOP",
                countdown ? "TIMER" : "STOPWATCH");
}

void onResetShort() {
  bool wasRunning = running;
  running = false;
  accumMs = 0;
  if (countdown && !wasRunning) {
    presetMs += 10000UL;
    if (presetMs > 600000UL) presetMs = 10000UL;
    Serial.printf("TIMER set: %lu giay\r\n", presetMs / 1000UL);
  } else {
    Serial.print("RESET\r\n");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_SS, INPUT_PULLUP);
  pinMode(BTN_RST, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  disp.setBrightness(5);
  disp.showNumberDecEx(0, 0x40, true);
  Serial.print("LAB 15 - MO RONG 1: STOPWATCH + TIMER\r\n");
  Serial.print("Giu START 1s khi dung: doi che do. START ngan: chay/dung.\r\n");
  Serial.print("TIMER dung: RESET ngan +10s; RESET giu 1s: doi hien thi.\r\n");
}

void loop() {
  unsigned long now = millis();
  startButton.update(now);
  resetButton.update(now);

  if (startButton.released) {
    if (startButton.heldMs >= 1000UL && !running) {
      countdown = !countdown;
      if (countdown) presetMs = 30000UL;
      accumMs = 0;
      Serial.printf("Che do: %s%s\r\n",
                    countdown ? "TIMER" : "STOPWATCH",
                    countdown ? " (30s ban dau; RESET +10s)" : "");
    } else {
      startOrStop(now);
    }
  }

  if (resetButton.released) {
    if (resetButton.heldMs >= 1000UL) {
      mode = !mode;
      Serial.printf("Kieu hien thi: %s\r\n", mode == 0 ? "mm:ss" : "ss.cc");
    } else {
      onResetShort();
    }
  }

  unsigned long e = elapsedMs(now);
  if (countdown && running && e >= presetMs) {
    running = false;
    accumMs = presetMs;
    e = presetMs;
    tone(BUZZER, 1800, 600);
    Serial.print("HET GIO! Buzzer bao.\r\n");
  }

  static unsigned long lastDisplay = 0;
  if (now - lastDisplay < 30UL) return;
  lastDisplay = now;

  unsigned long showMs = countdown
      ? (e >= presetMs ? 0UL : presetMs - e) : e;
  int value;
  if (mode == 0) {
    // mm:ss, gioi han 99:59 tren 4 digit
    unsigned long seconds = showMs / 1000UL;
    value = ((seconds / 60UL) % 100UL) * 100UL + (seconds % 60UL);
  } else {
    // ss.cc: giay va 1/100 giay (lap lai moi 100 giay)
    value = (showMs / 10UL) % 10000UL;
  }
  bool colon = mode != 0 || !running || (now % 1000UL < 500UL);
  disp.showNumberDecEx(value, colon ? 0x40 : 0, true);
}
