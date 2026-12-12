/*
 * LAB 16 - BAI TAP MO RONG 3: TU VE SPRITE PAC-MAN 8x8
 * ESP32-S3: DIN=GPIO11, CS=GPIO10, CLK=GPIO12, FX=GPIO4.
 * Pac-Man gom 4 khung hinh tu ve, moi khung 8 cot LED.
 * MD_Parola PA_SPRITE phat hinh dong khi chu vao/ra.
 * Nut FX doi hieu ung; Serial nhap noi dung chu moi.
 */
#include <Arduino.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <stdio.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define DATA_PIN 11
#define CLK_PIN 12
#define CS_PIN 10
#define BTN_PIN 4
#define SPRITE_WIDTH 8
#define SPRITE_FRAMES 4

MD_Parola P(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

// Tu ve 4 frame 8x8 theo cot: ngậm -> hé -> mở rộng -> hé.
const uint8_t PROGMEM PACMAN[SPRITE_WIDTH * SPRITE_FRAMES] = {
  0x3C, 0x7E, 0xFF, 0xFB, 0xFF, 0xFF, 0x7E, 0x3C,
  0x3C, 0x7E, 0xFF, 0xFB, 0xE7, 0xE7, 0x00, 0x00,
  0x3C, 0x7E, 0xE7, 0xC3, 0xC3, 0x81, 0x00, 0x00,
  0x3C, 0x7E, 0xFF, 0xFB, 0xE7, 0xE7, 0x00, 0x00
};
static_assert(sizeof(PACMAN) == 32, "Pac-Man phai co 32 byte");

char message[96] = "PAC MAN";
const textEffect_t EFFECTS[] = {PA_SPRITE, PA_SCROLL_LEFT, PA_WIPE};
const char* EFFECT_NAMES[] = {"PAC-MAN SPRITE", "SCROLL LEFT", "WIPE"};
uint8_t effect = 0;

void restartDisplay() {
  textEffect_t e = EFFECTS[effect];
  P.displayClear();
  P.displayText(message, PA_CENTER, 55, 600, e, e);
}

void readSerial() {
  static char line[96]; static uint8_t len = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (len) {
        line[len] = '\0';
        snprintf(message, sizeof(message), "%s", line);
        len = 0;
        restartDisplay();
        Serial.printf("Chu moi: %s\r\n", message);
      }
    } else if (len < sizeof(line) - 1) line[len++] = c;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  P.begin(); P.setIntensity(4);
  P.setSpriteData(PACMAN, SPRITE_WIDTH, SPRITE_FRAMES,
                  PACMAN, SPRITE_WIDTH, SPRITE_FRAMES);
  restartDisplay();
  Serial.print("LAB 16 - MR3: Pac-Man tu ve (4 frame)\r\n");
  Serial.print("Nhan FX de doi hieu ung, Serial de doi chu\r\n");
}

void loop() {
  if (P.displayAnimate()) P.displayReset();

  static int lastBtn = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != lastBtn && millis() - tb >= 50) {
    tb = millis(); lastBtn = b;
    if (b == LOW) {
      effect = (effect + 1) % (sizeof(EFFECTS) / sizeof(EFFECTS[0]));
      restartDisplay();
      Serial.printf("Hieu ung: %s\r\n", EFFECT_NAMES[effect]);
    }
  }
  readSerial();
}
