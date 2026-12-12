/*
 * LAB 26 - Bài mở rộng 3: Serial Plotter hai đường temp/setpoint.
 * Mỗi mẫu đã chuyển đổi (~800 ms) xuất đúng một dòng hai giá trị.
 * Giữ thermostat +/-0.5 C, DS18B20 GPIO14, relay GPIO39, biến trở GPIO1.
 * Mẫu lỗi: tắt sưởi, LCD báo lỗi; không in số đo cũ/giá trị giả lên đồ thị.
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

float tempC = NAN;

void setup() {
  Serial.begin(115200);
  digitalWrite(OUTPUT_PIN, RELAY_OFF_LEVEL); pinMode(OUTPUT_PIN, OUTPUT);
  beginSensors();
  startConversion();
  // Không in lời chào/chẩn đoán lên Serial để dữ liệu Plotter luôn sạch.
}

void loop() {
  readSetpoint();
  if (millis() - conversionStart >= CONVERSION_MS) {
    const float t = sensors.getTempCByIndex(0);
    tempC = validTemp(t) ? t : NAN;
    controlHeater(tempC);
    if (validTemp(tempC)) Serial.printf("temp:%.2f\tsetpoint:%.2f\n", tempC, setpoint);
    startConversion();
  }
  controlHeater(tempC);
  if (millis() - lastLCD >= 400) {
    lastLCD = millis();
    char line[32];
    if (validTemp(tempC)) snprintf(line, sizeof(line), "T:%5.1f SP:%4.1f", tempC, setpoint);
    else snprintf(line, sizeof(line), "DS18B20: CHO/LOI");
    lcdLine(0, line);
    snprintf(line, sizeof(line), "Suoi: %s", heaterOn ? "BAT" : "TAT");
    lcdLine(1, line);
  }
}
