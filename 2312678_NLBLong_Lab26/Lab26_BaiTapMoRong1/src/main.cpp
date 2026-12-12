/*
 * LAB 26 - Bài mở rộng 1: Hai DS18B20 trên cùng bus GPIO14.
 * ROM riêng cho từng cảm biến; chuyển đổi đồng thời, đọc bằng getTempC(ROM).
 * T1 (ROM nhỏ hơn) điều khiển sưởi, T2 dùng quan sát độc lập.
 * LCD luân phiên T1/T2; Serial ghi ROM và nhiệt độ. Không dùng delay().
 */
#include <Arduino.h>
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

constexpr uint8_t ONE_WIRE_PIN = 14, POT_PIN = 1, OUTPUT_PIN = 39;
constexpr unsigned long CONVERSION_MS = 800;  // 12 bit: cho ít nhất 750 ms
OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature sensors(&oneWire);
LiquidCrystal_I2C lcd(0x27, 16, 2);
unsigned long conversionStart = 0, lastLCD = 0, lastPot = 0;
float setpoint = 25.0f;

bool validTemp(float t) {
  return isfinite(t) && t != DEVICE_DISCONNECTED_C && t >= -55.0f && t <= 125.0f;
}

void readSetpoint() {
  if (millis() - lastPot >= 50) {
    lastPot = millis();
    setpoint = 15.0f + analogRead(POT_PIN) * 20.0f / 4095.0f;
  }
}

// Ghi đủ 16 ký tự, tránh chữ/số cũ còn sót trên LCD.
void lcdLine(uint8_t row, const char* text) {
  lcd.setCursor(0, row);
  bool ended = false;
  for (uint8_t i = 0; i < 16; ++i) {
    if (!ended && text[i] == '\0') ended = true;
    lcd.print(ended ? ' ' : text[i]);
  }
}

void beginSensors() {
  analogReadResolution(12);
  setpoint = 15.0f + analogRead(POT_PIN) * 20.0f / 4095.0f;
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  sensors.begin();
  sensors.setResolution(12);
  sensors.setWaitForConversion(false);
}

void startConversion() {
  sensors.requestTemperatures();
  conversionStart = millis();
}
constexpr float HYST = 0.5f;
bool heaterOn = false;
// Relay mặc định trong diagram: transistor=npn, IN=LOW đóng COM-NO.
// Giữ kết nối gốc, tách trạng thái logic BAT/TAT khỏi mức điện GPIO.
constexpr uint8_t RELAY_ON_LEVEL = HIGH, RELAY_OFF_LEVEL = LOW;

void controlHeater(float t) {
  if (!validTemp(t)) heaterOn = false;
  else if (!heaterOn && t < setpoint - HYST) heaterOn = true;
  else if (heaterOn && t > setpoint + HYST) heaterOn = false;
  digitalWrite(OUTPUT_PIN, heaterOn ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
}

constexpr uint8_t MAX_SENSORS = 4;
DeviceAddress addresses[MAX_SENSORS];
float temperatures[MAX_SENSORS] = {NAN, NAN, NAN, NAN};
uint8_t sensorCount = 0;

void printROM(const uint8_t* rom) {
  for (uint8_t i = 0; i < 8; ++i) Serial.printf("%02X", rom[i]);
}

void discoverSensors() {
  DeviceAddress found;
  oneWire.reset_search();
  while (oneWire.search(found)) {
    if (found[0] != 0x28 || OneWire::crc8(found, 7) != found[7]) continue;
    if (sensorCount == MAX_SENSORS) {
      Serial.println("Chi xu ly toi da 4 DS18B20."); break;
    }
    memcpy(addresses[sensorCount++], found, sizeof(DeviceAddress));
  }
  // Sắp theo ROM để T1/T2 không phụ thuộc thứ tự tìm kiếm trên bus.
  for (uint8_t i = 0; i < sensorCount; ++i) {
    for (uint8_t j = i + 1; j < sensorCount; ++j) {
      if (memcmp(addresses[i], addresses[j], sizeof(DeviceAddress)) > 0) {
        DeviceAddress tmp;
        memcpy(tmp, addresses[i], sizeof(tmp));
        memcpy(addresses[i], addresses[j], sizeof(tmp));
        memcpy(addresses[j], tmp, sizeof(tmp));
      }
    }
    sensors.setResolution(addresses[i], 12);
    Serial.printf("T%u ROM=", i + 1); printROM(addresses[i]); Serial.println();
  }
  Serial.printf("So DS18B20 hop le: %u\n", sensorCount);
}

void setup() {
  Serial.begin(115200);
  digitalWrite(OUTPUT_PIN, RELAY_OFF_LEVEL); pinMode(OUTPUT_PIN, OUTPUT);
  beginSensors();
  discoverSensors();
  startConversion();
}

void loop() {
  readSetpoint();
  if (millis() - conversionStart >= CONVERSION_MS) {
    for (uint8_t i = 0; i < sensorCount; ++i) {
      float t = sensors.getTempC(addresses[i]);  // chọn đúng ROM, không đọc theo index
      temperatures[i] = validTemp(t) ? t : NAN;
      Serial.printf("T%u[", i + 1); printROM(addresses[i]);
      if (validTemp(t)) Serial.printf("]=%.2f C | ", t);
      else Serial.print("]=LOI | ");
    }
    controlHeater(sensorCount ? temperatures[0] : NAN);
    Serial.printf("SP=%.2f C | suoi=%s\n", setpoint, heaterOn ? "BAT" : "TAT");
    startConversion();
  }
  controlHeater(sensorCount ? temperatures[0] : NAN);
  if (millis() - lastLCD >= 400) {
    lastLCD = millis();
    char line[32];
    if (sensorCount == 0) lcdLine(0, "Khong co DS18B20");
    else {
      uint8_t i = (millis() / 2000UL) % sensorCount;
      if (validTemp(temperatures[i])) snprintf(line, sizeof(line), "T%u:%7.2f C", i+1, temperatures[i]);
      else snprintf(line, sizeof(line), "T%u: LOI/C HO DOI", i+1);
      lcdLine(0, line);
    }
    snprintf(line, sizeof(line), "SP:%4.1f %s", setpoint, heaterOn ? "BAT" : "TAT");
    lcdLine(1, line);
  }
}
