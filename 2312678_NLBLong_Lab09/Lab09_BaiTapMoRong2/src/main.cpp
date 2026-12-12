/*
 * LAB 09 - Bài tập mở rộng 2: Hiển thị giá trị DIP qua 74HC595 của Lab 08
 * ESP32-S3-DevKitC-1; giữ DIP1..8 GPIO4,5,6,7,15,16,18,8 và LED17.
 * 74HC595: DS GPIO11, SHCP GPIO12, STCP GPIO10; VCC/MR 3V3, GND/OE GND.
 * Q0..Q7 -> điện trở 220 ohm từng kênh -> A1..A8 của LED bar.
 * Bit 0 (DIP8) ra Q0; bit 7 (DIP1) ra Q7. Giữ LED17 nháy như bài gốc.
 */

#include <Arduino.h>
#include <stdio.h>

#define LED_PIN 17
const int DIP[8] = {4, 5, 6, 7, 15, 16, 18, 8};
const uint32_t DEBOUNCE_MS = 40;
uint8_t dipValue = 0, candidate = 0;
uint32_t changedAt = 0;
bool dipReady = false;

uint8_t readDip() {
  uint8_t value = 0;
  for (uint8_t i = 0; i < 8; ++i) {
    value <<= 1;
    if (digitalRead(DIP[i]) == LOW) value |= 1u;
  }
  return value; // DIP1 = bit 7; DIP8 = bit 0; ON = LOW = 1.
}

void printBinary(uint8_t value) {
  for (int i = 7; i >= 0; --i) Serial.print((value >> i) & 1u);
}

void setupInputs() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  for (int pin : DIP) pinMode(pin, INPUT_PULLUP);
  candidate = readDip();
  changedAt = millis();
}

// Chỉ nhận bộ DIP sau khi cả giá trị ổn định 40 ms.
bool dipChanged(uint32_t now) {
  const uint8_t value = readDip();
  if (value != candidate) { candidate = value; changedAt = now; }
  if ((!dipReady || candidate != dipValue) && uint32_t(now - changedAt) >= DEBOUNCE_MS) {
    dipValue = candidate;
    dipReady = true;
    return true;
  }
  return false;
}

uint32_t lastToggle = 0;
bool ledOn = false;

void restartBlink(uint32_t now) {
  ledOn = false;
  lastToggle = now;
  digitalWrite(LED_PIN, LOW);
}

void updateBlink(uint32_t now) {
  if (!dipReady || dipValue == 0) return;
  const uint32_t interval = uint32_t(dipValue) * 10u;
  if (uint32_t(now - lastToggle) >= interval) {
    lastToggle = now;
    ledOn = !ledOn;
    digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
  }
}

#define DATA_PIN  11
#define CLOCK_PIN 12
#define LATCH_PIN 10

void write595(uint8_t value) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, value);
  digitalWrite(LATCH_PIN, HIGH); // Chốt đồng thời 8 ngõ ra.
}

void setup() {
  setupInputs();
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  digitalWrite(CLOCK_PIN, LOW);
  write595(0);
  Serial.println("LAB 09 - Mo rong 2: DIP -> 74HC595 -> LED bar");
}

void loop() {
  const uint32_t now = millis();
  if (dipChanged(now)) {
    write595(dipValue);
    restartBlink(now);
    Serial.print("BIN "); printBinary(dipValue);
    Serial.printf(" | DEC %u | HEX 0x%02X | da xuat Q7..Q0\r\n",
                  unsigned(dipValue), unsigned(dipValue));
  }
  updateBlink(now);
}
