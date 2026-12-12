/*
 * LAB 16 - Ma trận LED MAX7219 (4 module 8x8) với MD_Parola
 * DIN GPIO11, CS GPIO10, CLK GPIO12. Nút GPIO4 đổi hiệu ứng.
 * Gõ nội dung mới vào Serial Monitor (kết thúc bằng Enter) để đổi chữ.
 */
#include <Arduino.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW   // Wokwi mô phỏng loại FC-16
#define MAX_DEVICES 4
#define DATA_PIN 11
#define CLK_PIN  12
#define CS_PIN   10
#define BTN_PIN  4

MD_Parola P(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

char message[100] = "DLU - IoT Lab ESP32-S3";
const textEffect_t EFFECTS[] = {PA_SCROLL_LEFT, PA_SCROLL_UP, PA_OPENING_CURSOR, PA_WIPE, PA_FADE, PA_GROW_UP};
const char* EFFECT_NAME[] = {"SCROLL_LEFT", "SCROLL_UP", "OPENING_CURSOR", "WIPE", "FADE", "GROW_UP"};
int effect = 0;

void restart() {
  textEffect_t e = EFFECTS[effect];
  P.displayText(message, PA_CENTER, 60, 1500, e, e == PA_SCROLL_LEFT ? PA_SCROLL_LEFT : e);
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  P.begin();
  P.setIntensity(4);
  restart();
  Serial.println("LAB 16 - Go chu roi Enter de hien thi");
}

void loop() {
  if (P.displayAnimate()) P.displayReset();   // chạy lại khi xong

  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) {
    tb = millis(); last = b;
    if (b == LOW) { effect = (effect + 1) % 6; restart(); Serial.printf("Hieu ung: %s\n", EFFECT_NAME[effect]); }
  }

  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s.length()) {
      s.toCharArray(message, sizeof(message));
      P.displayClear(); restart();
      Serial.printf("Noi dung moi: %s\n", message);
    }
  }
}
