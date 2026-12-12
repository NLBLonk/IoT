/*
 * LAB 02 - BAI TAP MO RONG 1: THEM CHE DO DEM
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * LED do: GPIO17; LED vang: GPIO16; LED xanh: GPIO15.
 * Moi LED qua dien tro 220 ohm, chan am noi GND.
 *
 * Binh thuong: DO 5 s -> XANH 4 s -> VANG 2 s -> lap lai.
 * Che do dem: do va xanh tat; vang sang 500 ms, tat 500 ms.
 * Gui N/n tren Serial de vao che do dem; D/d de ve binh thuong.
 * Khi tro ve binh thuong, chu trinh bat dau lai tu den DO.
 * Dung FSM va millis(), khong dung delay(). Serial dung \r\n.
 */
#include <Arduino.h>

#define LED_RED    17
#define LED_YELLOW 16
#define LED_GREEN  15

enum Light { RED, GREEN, YELLOW, NIGHT };

// Ba phan tu ung voi RED, GREEN, YELLOW; NIGHT co timer rieng.
const unsigned long DURATION[] = { 5000, 4000, 2000 };
const char* NAME[] = { "DO", "XANH", "VANG" };
const unsigned long BLINK_MS = 500;

Light state = RED;
unsigned long stateStart = 0;
unsigned long lastBlink = 0;
int lastSecShown = -1;
bool yellowState = false;

void apply(Light s) {
  digitalWrite(LED_RED, s == RED ? HIGH : LOW);
  digitalWrite(LED_GREEN, s == GREEN ? HIGH : LOW);
  digitalWrite(LED_YELLOW,
               (s == YELLOW || (s == NIGHT && yellowState)) ? HIGH : LOW);
}

void enterState(Light next, unsigned long now) {
  state = next;
  stateStart = now;
  lastSecShown = -1;

  if (state == NIGHT) {
    yellowState = true;  // Bat dau che do dem bang den vang sang.
    lastBlink = now;
    apply(state);
    Serial.printf("\r\n==> CHE DO DEM: vang nhap nhay 500 ms\r\n");
  } else {
    apply(state);
    Serial.printf("\r\n==> Den %s (%lu s)\r\n",
                  NAME[state], DURATION[state] / 1000);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);

  Serial.printf("LAB 02 - Bai mo rong 1: che do dem\r\n");
  Serial.printf("Gui N: che do dem | Gui D: binh thuong\r\n");
  enterState(RED, millis());
}

void loop() {
  // Moi vong loop doc mot ky tu; bo qua Enter va ky tu khac.
  if (Serial.available() > 0) {
    char command = Serial.read();

    if ((command == 'N' || command == 'n') && state != NIGHT) {
      enterState(NIGHT, millis());
    } else if ((command == 'D' || command == 'd') && state == NIGHT) {
      enterState(RED, millis());
    }
  }

  unsigned long now = millis();

  if (state == NIGHT) {
    if (now - lastBlink >= BLINK_MS) {  // An toan khi millis() tran so.
      lastBlink = now;
      yellowState = !yellowState;
      digitalWrite(LED_YELLOW, yellowState ? HIGH : LOW);

      Serial.printf("[%7lu ms] DEM | LED VANG: %s\r\n",
                    now, yellowState ? "BAT" : "TAT");
    }
    return;
  }

  // Che do binh thuong: DO -> XANH -> VANG -> DO.
  unsigned long elapsed = now - stateStart;
  if (elapsed >= DURATION[state]) {
    Light next = (state == RED) ? GREEN : (state == GREEN) ? YELLOW : RED;
    enterState(next, now);
    return;
  }

  int remain = (DURATION[state] - elapsed + 999) / 1000;
  if (remain != lastSecShown) {
    lastSecShown = remain;
    Serial.printf("  con %d s\r\n", remain);
  }
}