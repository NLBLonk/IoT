
/*
 * LAB 02 - BAI TAP MO RONG 3: DEN GIAO THONG NGA TU 2 HUONG
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 *
 * Huong 1 (Bac - Nam):
 * LED do: GPIO17; vang: GPIO16; xanh: GPIO15.
 *
 * Huong 2 (Dong - Tay):
 * LED do: GPIO40; vang: GPIO39; xanh: GPIO38.
 *
 * Moi LED qua dien tro 220 ohm, chan am noi GND.
 *
 * Hoat dong:
 * Huong 1 XANH, huong 2 DO: 4 s.
 * Huong 1 VANG, huong 2 DO: 2 s.
 * Huong 1 DO, huong 2 XANH: 4 s.
 * Huong 1 DO, huong 2 VANG: 2 s.
 *
 * Hai huong khong duoc XANH cung luc.
 * Chu ky lap lai lien tuc, tong thoi gian 12 s.
 * Su dung State Machine va millis(), khong dung delay().
 * Serial dung \r\n va dem nguoc thoi gian tung giay.
 */

#include <Arduino.h>

// Huong 1: Bac - Nam
#define LED_RED_1     17
#define LED_YELLOW_1  16
#define LED_GREEN_1   15

// Huong 2: Dong - Tay
#define LED_RED_2     40
#define LED_YELLOW_2  39
#define LED_GREEN_2   38

enum Light {
  GREEN_1,
  YELLOW_1,
  GREEN_2,
  YELLOW_2
};

const unsigned long DURATION[] = {
  4000, 2000, 4000, 2000
};

const char* NAME[] = {
  "HUONG 1 XANH - HUONG 2 DO",
  "HUONG 1 VANG - HUONG 2 DO",
  "HUONG 1 DO - HUONG 2 XANH",
  "HUONG 1 DO - HUONG 2 VANG"
};

Light state = GREEN_1;
unsigned long stateStart = 0;
int lastSecShown = -1;

void apply(Light s) {
  // Dieu khien LED huong 1
  digitalWrite(LED_RED_1,    s == GREEN_2 || s == YELLOW_2);
  digitalWrite(LED_GREEN_1,  s == GREEN_1);
  digitalWrite(LED_YELLOW_1, s == YELLOW_1);

  // Dieu khien LED huong 2
  digitalWrite(LED_RED_2,    s == GREEN_1 || s == YELLOW_1);
  digitalWrite(LED_GREEN_2,  s == GREEN_2);
  digitalWrite(LED_YELLOW_2, s == YELLOW_2);

  Serial.printf("\r\n==> %s (%lu s)\r\n",
                NAME[s], DURATION[s] / 1000);
}

void setup() {
  Serial.begin(115200);

  // Cau hinh LED huong 1
  pinMode(LED_RED_1, OUTPUT);
  pinMode(LED_YELLOW_1, OUTPUT);
  pinMode(LED_GREEN_1, OUTPUT);

  // Cau hinh LED huong 2
  pinMode(LED_RED_2, OUTPUT);
  pinMode(LED_YELLOW_2, OUTPUT);
  pinMode(LED_GREEN_2, OUTPUT);

  stateStart = millis();
  apply(state);
}

void loop() {
  unsigned long elapsed = millis() - stateStart;

  if (elapsed >= DURATION[state]) {
    state = (state == GREEN_1) ? YELLOW_1 :
            (state == YELLOW_1) ? GREEN_2 :
            (state == GREEN_2) ? YELLOW_2 : GREEN_1;

    stateStart = millis();
    lastSecShown = -1;
    apply(state);
    return;
  }

  // Dem nguoc thoi gian theo giay
  int remain = (DURATION[state] - elapsed + 999) / 1000;

  if (remain != lastSecShown) {
    lastSecShown = remain;
    Serial.printf("  con %d s\r\n", remain);
  }
}
