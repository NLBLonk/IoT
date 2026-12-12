/*
 * LAB 09 - Bài tập mở rộng 1: Chọn device ID bằng DIP cho các lab MQTT sau
 * Board: ESP32-S3-DevKitC-1 (PlatformIO + Wokwi), Serial 115200.
 * DIP1..8: GPIO4,5,6,7,15,16,18,8; INPUT_PULLUP, ON = LOW = bit 1.
 * DIP1 = MSB; ID 0..255 dùng tạo MQTT client ID và topic riêng.
 * Chưa kết nối broker: bài này chuẩn bị định danh để dùng ở lab MQTT sau.
 * LED17 giữ chức năng nháy: đổi trạng thái mỗi ID*10 ms, ID 0 = tắt.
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

uint8_t deviceId = 0;
char mqttClientId[24] = "";
char dataTopic[40] = "";

void updateDeviceConfig(uint8_t value) {
  deviceId = value; // Dùng đủ 8 bit, chấp nhận ID 0..255.
  snprintf(mqttClientId, sizeof(mqttClientId), "esp32s3-%03u", unsigned(deviceId));
  snprintf(dataTopic, sizeof(dataTopic), "iot/device/%03u/data", unsigned(deviceId));
}

void setup() {
  setupInputs();
  Serial.println("LAB 09 - Mo rong 1: DIP chon device ID 0..255");
}

void loop() {
  const uint32_t now = millis();
  if (dipChanged(now)) {
    updateDeviceConfig(dipValue);
    restartBlink(now);
    Serial.print("BIN "); printBinary(dipValue);
    Serial.printf(" | DEC %u | HEX 0x%02X\r\n", unsigned(deviceId), unsigned(deviceId));
    Serial.printf("CLIENT_ID: %s\r\nTOPIC: %s\r\n", mqttClientId, dataTopic);
  }
  updateBlink(now);
}
