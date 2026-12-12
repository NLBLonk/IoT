/*
 * LAB 09 - Đọc DIP switch 8 bit -> số nhị phân, điều khiển tốc độ nháy LED
 * DIP 1..8 nối GPIO 4,5,6,7,15,16,18,8 (INPUT_PULLUP, gạt ON = LOW = bit 1)
 * LED GPIO17 nháy với chu kỳ = giá trị * 10 ms (0 = tắt).
 */
#include <Arduino.h>

#define LED_PIN 17
const int DIP[8] = {4, 5, 6, 7, 15, 16, 18, 8};   // DIP1 = bit 7 (MSB) ... DIP8 = bit 0

uint8_t readDip() {
  uint8_t v = 0;
  for (int i = 0; i < 8; i++) {
    v <<= 1;
    if (digitalRead(DIP[i]) == LOW) v |= 1;
  }
  return v;
}

void printBinary(uint8_t v) {
  for (int i = 7; i >= 0; i--) Serial.print((v >> i) & 1);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  for (int i = 0; i < 8; i++) pinMode(DIP[i], INPUT_PULLUP);
  Serial.println("LAB 09 - Gat DIP switch de doi gia tri");
}

void loop() {
  static int lastVal = -1;
  uint8_t v = readDip();
  if (v != lastVal) {
    lastVal = v;
    Serial.print("BIN "); printBinary(v);
    Serial.printf(" | DEC %3u | HEX 0x%02X | chu ky nhay %u ms\n", v, v, v * 10);
  }
  static unsigned long t = 0; static bool on = false;
  if (v == 0) { digitalWrite(LED_PIN, LOW); return; }
  if (millis() - t >= (unsigned long)v * 10) { t = millis(); on = !on; digitalWrite(LED_PIN, on); }
}
