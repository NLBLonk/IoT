/*
 * LAB 16 - BAI TAP MO RONG 2: CHIA 2 VUNG (ZONE)
 * ESP32-S3: MAX7219 DIN=11, CS=10, CLK=12; FX=4.
 * 4 module: zone 1 (ben trai, module 2..3) = dong ho HH:MM;
 *           zone 0 (ben phai, module 0..1) = chu chay.
 * Font 3x5 tu ve de HH:MM vua 16 cot LED; khong can RTC.
 * Dong ho khoi dau 12:00, co the cai lai bang Serial: TIME 08:30
 * Goi noi dung khac tren Serial de doi chu chay; nut FX doi toc do.
 */
#include <Arduino.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <stdio.h>
#include <string.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define DATA_PIN 11
#define CLK_PIN 12
#define CS_PIN 10
#define BTN_PIN 4
#define ZONE_TEXT 0
#define ZONE_CLOCK 1

MD_Parola P(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
char message[96] = "DLU - IoT Lab";
char clockText[6] = "12:00";
unsigned long clockEpoch = 0;
uint16_t clockStartMinute = 12 * 60;
uint8_t speedIndex = 0;
const uint16_t SPEEDS[] = {60, 40, 25};

// Moi ky tu gom 1 byte rong va 3 byte cot, 5 pixel cao.
// Bat dau tu bit 1 de giua chu so tren ma tran 8x8.
static const uint8_t TINY_NUMBERS[10][4] = {
  {3, 0x3E, 0x22, 0x3E},
  {3, 0x24, 0x3E, 0x20},
  {3, 0x3A, 0x2A, 0x2E},
  {3, 0x2A, 0x2A, 0x3E},
  {3, 0x0E, 0x08, 0x3E},
  {3, 0x2E, 0x2A, 0x3A},
  {3, 0x3E, 0x2A, 0x3A},
  {3, 0x02, 0x3A, 0x06},
  {3, 0x3E, 0x2A, 0x3E},
  {3, 0x2E, 0x2A, 0x3E}
};
static const uint8_t TINY_COLON[2] = {1, 0x14};

void updateClock(bool force = false) {
  uint32_t minutesElapsed = (millis() - clockEpoch) / 60000UL;
  uint16_t minutes = (clockStartMinute + minutesElapsed) % 1440;
  char value[6];
  snprintf(value, sizeof(value), "%02u:%02u", minutes / 60, minutes % 60);
  if (force || strcmp(value, clockText) != 0) {
    strcpy(clockText, value);
    P.displayZoneText(ZONE_CLOCK, clockText, PA_CENTER, 50, 0, PA_PRINT, PA_NO_EFFECT);
    P.displayReset(ZONE_CLOCK);
  }
}

void startText() {
  P.displayZoneText(ZONE_TEXT, message, PA_LEFT,
                    SPEEDS[speedIndex], 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
  P.displayReset(ZONE_TEXT);
}

void processSerialLine(const char* line) {
  unsigned int hh, mm;
  char tail;
  if (strncmp(line, "TIME ", 5) == 0) {
    if (sscanf(line + 5, "%2u:%2u%c", &hh, &mm, &tail) == 2 && hh < 24 && mm < 60) {
      clockStartMinute = hh * 60 + mm;
      clockEpoch = millis();
      updateClock(true);
      Serial.printf("Gio da cai: %02u:%02u\r\n", hh, mm);
    } else {
      Serial.print("Sai dinh dang. Vi du: TIME 08:30\r\n");
    }
  } else if (*line) {
    snprintf(message, sizeof(message), "%s", line);
    startText();
    Serial.printf("Chu moi: %s\r\n", message);
  }
}

void readSerial() {
  static char line[96]; static uint8_t len = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (len) { line[len] = '\0'; processSerialLine(line); len = 0; }
    } else if (len < sizeof(line) - 1) line[len++] = c;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  P.begin(2);
  // Trong chuoi FC-16, module 0 o ben phai.
  P.setZone(ZONE_TEXT, 0, 1);
  P.setZone(ZONE_CLOCK, 2, 3);
  P.setIntensity(4);
  P.setCharSpacing(ZONE_CLOCK, 0);
  for (uint8_t i = 0; i < 10; ++i) P.addChar(ZONE_CLOCK, '0' + i, TINY_NUMBERS[i]);
  P.addChar(ZONE_CLOCK, ':', TINY_COLON);
  startText();
  updateClock(true);
  Serial.print("LAB 16 - MR2: TIME HH:MM hoac nhap chu, FX doi toc do\r\n");
  Serial.print("Luu y: gio mo phong chay theo millis(), khong co RTC\r\n");
}

void loop() {
  P.displayAnimate();
  if (P.getZoneStatus(ZONE_TEXT)) P.displayReset(ZONE_TEXT);
  updateClock();

  static int lastBtn = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != lastBtn && millis() - tb >= 50) {
    tb = millis(); lastBtn = b;
    if (b == LOW) {
      speedIndex = (speedIndex + 1) % 3;
      startText();
      Serial.printf("Toc do chu chay: %u ms\r\n", SPEEDS[speedIndex]);
    }
  }
  readSerial();
}
