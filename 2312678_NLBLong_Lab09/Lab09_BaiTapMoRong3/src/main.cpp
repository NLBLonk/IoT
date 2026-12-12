/*
 * LAB 09 - Bài tập mở rộng 3: Kiểm tra parity và báo lỗi
 * ESP32-S3-DevKitC-1; giữ nguyên DIP và LED GPIO17 của bài gốc.
 * Quy ước khung 8 bit: DIP1..7 = 7 bit dữ liệu, DIP8 = bit parity.
 * Mặc định parity chẵn: tổng số bit 1 của cả khung phải chẵn.
 * LED17 sáng liên tục khi sai parity, tắt khi đúng; Serial in chi tiết.
 * Không kế thừa MQTT hoặc 74HC595 của các câu khác; không dùng delay().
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

const bool EVEN_PARITY = true; // true: parity chẵn; false: parity lẻ.

uint8_t countOnes(uint8_t value) {
  uint8_t count = 0;
  while (value != 0) { count += value & 1u; value >>= 1; }
  return count;
}

uint8_t expectedParity(uint8_t data) {
  const uint8_t odd = countOnes(data) & 1u;
  return EVEN_PARITY ? odd : (odd ^ 1u);
}

bool parityError(uint8_t frame) {
  const uint8_t data = frame >> 1; // DIP1..7: 7 bit dữ liệu.
  const uint8_t received = frame & 1u; // DIP8: parity nhận được.
  return received != expectedParity(data);
}

void setup() {
  setupInputs();
  Serial.println("LAB 09 - Mo rong 3: DIP1..7 = DATA, DIP8 = PARITY");
  Serial.printf("Che do: parity %s | LED17 sang = LOI\r\n", EVEN_PARITY ? "CHAN" : "LE");
}

void loop() {
  const uint32_t now = millis();
  if (!dipChanged(now)) return;
  const uint8_t data = dipValue >> 1;
  const uint8_t received = dipValue & 1u;
  const uint8_t expected = expectedParity(data);
  const bool error = parityError(dipValue);
  digitalWrite(LED_PIN, error ? HIGH : LOW);
  Serial.print("FRAME "); printBinary(dipValue);
  Serial.printf(" | DATA %u | P nhan %u | P dung %u | %s\r\n",
                unsigned(data), unsigned(received), unsigned(expected), error ? "LOI PARITY" : "OK");
}
