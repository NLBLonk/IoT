/*
 * LAB 02 - BAI TAP MO RONG 2: NUT CHO NGUOI DI BO
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LED do: GPIO17; vang: GPIO16; xanh: GPIO15.
 * Moi LED qua dien tro 220 ohm, chan am noi GND.
 * Nut: chan 1.l noi GPIO4, chan 2.l noi GND; dung INPUT_PULLUP.
 *
 * Binh thuong: DO 5 s -> XANH 4 s -> VANG 2 s -> lap lai.
 * Nhan nut khi XANH: rut thoi gian con lai xuong toi da 1 s.
 * Neu XANH da con <= 1 s, giu thoi diem ket thuc, khong keo dai.
 * Nhan khi DO/VANG: bo qua. Giu nut khong tao nhieu lan nhan.
 * Chong doi nut 50 ms bang millis(), khong dung delay().
 * Serial dung \r\n va in moc thoi gian de kiem tra.
 */
#include <Arduino.h>

#define LED_RED    17
#define LED_YELLOW 16
#define LED_GREEN  15
#define BUTTON_PIN 4

enum Light { RED, GREEN, YELLOW };
const unsigned long DURATION[] = { 5000, 4000, 2000 };
const char* NAME[] = { "DO", "XANH", "VANG" };
const unsigned long SHORT_GREEN_MS = 1000;
const unsigned long DEBOUNCE_MS = 50;

Light state = RED;
unsigned long stateStart = 0;
unsigned long currentDuration = 5000;
int lastSecShown = -1;

int lastButtonReading = HIGH;
int buttonState = HIGH;
unsigned long lastDebounceTime = 0;

void apply(Light s) {
  digitalWrite(LED_RED, s == RED ? HIGH : LOW);
  digitalWrite(LED_GREEN, s == GREEN ? HIGH : LOW);
  digitalWrite(LED_YELLOW, s == YELLOW ? HIGH : LOW);
}

void enterState(Light next, unsigned long now) {
  state = next;
  stateStart = now;
  currentDuration = DURATION[state];  // Moi chu ky dung lai thoi gian goc.
  lastSecShown = -1;
  apply(state);

  Serial.printf("\r\n[%7lu ms] ==> Den %s (%lu s)\r\n",
                now, NAME[state], currentDuration / 1000);
}

bool buttonPressed(unsigned long now) {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonReading) {
    lastButtonReading = reading;
    lastDebounceTime = now;
  }

  // Chi chap nhan trang thai nut sau 50 ms on dinh.
  if (now - lastDebounceTime >= DEBOUNCE_MS && reading != buttonState) {
    buttonState = reading;
    return buttonState == LOW;  // Mot su kien moi khi nhan xuong.
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  lastButtonReading = digitalRead(BUTTON_PIN);
  buttonState = lastButtonReading;
  lastDebounceTime = millis();

  Serial.printf("LAB 02 - Bai mo rong 2: nut nguoi di bo\r\n");
  Serial.printf("Nhan nut khi den XANH de rut thoi gian con lai xuong 1 s.\r\n");
  enterState(RED, millis());
}

void loop() {
  unsigned long now = millis();
  bool pressed = buttonPressed(now);
  unsigned long elapsed = now - stateStart;

  // Het thoi gian thi chuyen mau; khong de nut keo dai pha da het.
  if (elapsed >= currentDuration) {
    Light next = (state == RED) ? GREEN : (state == GREEN) ? YELLOW : RED;
    enterState(next, now);
    return;
  }

  if (pressed) {
    if (state == GREEN) {
      unsigned long remaining = currentDuration - elapsed;

      if (remaining > SHORT_GREEN_MS) {
        currentDuration = elapsed + SHORT_GREEN_MS;
        lastSecShown = -1;
        Serial.printf("[%7lu ms] NUT: rut ngan XANH, con 1 s.\r\n", now);
      } else {
        Serial.printf("[%7lu ms] NUT: XANH da con <= 1 s, giu nguyen.\r\n", now);
      }
    } else {
      Serial.printf("[%7lu ms] NUT: dang den %s, bo qua.\r\n",
                    now, NAME[state]);
    }
  }

  int remain = (currentDuration - elapsed + 999) / 1000;
  if (remain != lastSecShown) {
    lastSecShown = remain;
    Serial.printf("  con %d s\r\n", remain);
  }
}