/*
 * LAB 26 - Bài mở rộng 2: PID -> PWM LED tải trên GPIO39, R 220 ohm.
 * Thay relay cơ bằng LED biểu diễn công suất 0..100%, 5 kHz, 8 bit.
 * PID tính mỗi lần nhận mẫu mới (~800 ms); D trên nhiệt độ, chống tích luỹ bão hoà.
 * Wokwi không tự làm nóng DS18B20 theo LED: chỉnh nhiệt độ cảm biến để thử.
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
#include <esp_arduino_version.h>

constexpr uint32_t PWM_HZ = 5000;
constexpr uint8_t PWM_BITS = 8, PWM_CHANNEL = 0;
constexpr float KP = 35.0f, KI = 1.5f, KD = 8.0f;
float tempC = NAN, output = 0;
bool pwmReady = false;
unsigned long lastPID = 0;
struct PIDController {
  float integral = 0, previousTemp = 0;
  bool hasPrevious = false;

  void reset() { integral = 0; previousTemp = 0; hasPrevious = false; }

  float update(float sp, float input, float dt) {
    if (!isfinite(sp) || !validTemp(input) || !isfinite(dt) || dt <= 0) {
      reset(); return 0;
    }
    const float error = sp - input;
    // D trên giá trị đo: đổi setpoint không tạo xung đạo hàm.
    const float derivative = hasPrevious ? -KD * (input - previousTemp) / dt : 0;
    const float candidate = fminf(255.0f, fmaxf(0.0f, integral + KI * error * dt));
    const float tentative = KP * error + candidate + derivative;
    // Không tích phân thêm theo hướng đẩy ngõ ra sâu hơn vào bão hoà.
    if (!((tentative > 255 && error > 0) || (tentative < 0 && error < 0))) {
      integral = candidate;
    }
    previousTemp = input; hasPrevious = true;
    return fminf(255.0f, fmaxf(0.0f, KP * error + integral + derivative));
  }
};
PIDController pid;

bool beginPWM() {
  pinMode(OUTPUT_PIN, OUTPUT); digitalWrite(OUTPUT_PIN, LOW);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  return ledcAttach(OUTPUT_PIN, PWM_HZ, PWM_BITS);
#else
  if (ledcSetup(PWM_CHANNEL, PWM_HZ, PWM_BITS) == 0) return false;
  ledcAttachPin(OUTPUT_PIN, PWM_CHANNEL);
  return true;
#endif
}

void writePWM(float duty) {
  if (!pwmReady) { digitalWrite(OUTPUT_PIN, LOW); return; }
  uint32_t value = (uint32_t)lroundf(fminf(255.0f, fmaxf(0.0f, duty)));
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  if (!ledcWrite(OUTPUT_PIN, value)) {
    ledcDetach(OUTPUT_PIN); pinMode(OUTPUT_PIN, OUTPUT);
    digitalWrite(OUTPUT_PIN, LOW); pwmReady = false; output = 0; pid.reset();
    Serial.println("LOI PWM: da tat ngo ra.");
  }
#else
  ledcWrite(PWM_CHANNEL, value);
#endif
}

void setup() {
  Serial.begin(115200);
  pwmReady = beginPWM();
  writePWM(0);
  beginSensors();
  Serial.printf("PID Kp=%.1f Ki=%.1f Kd=%.1f | PWM=%s\n", KP, KI, KD, pwmReady ? "OK" : "LOI");
  startConversion();
  lastPID = millis();
}

void loop() {
  readSetpoint();
  if (millis() - conversionStart >= CONVERSION_MS) {
    const unsigned long now = millis();
    const float dt = (now - lastPID) / 1000.0f;
    lastPID = now;
    const float t = sensors.getTempCByIndex(0);
    tempC = validTemp(t) ? t : NAN;
    if (validTemp(tempC) && pwmReady) output = pid.update(setpoint, tempC, dt);
    else { output = 0; pid.reset(); }
    writePWM(output);
    if (validTemp(tempC)) Serial.printf("temp:%.2f setpoint:%.2f pwm:%.1f\n", tempC, setpoint, output * 100 / 255);
    else Serial.println("DS18B20 LOI: PWM=0");
    startConversion();
  }
  if (millis() - lastLCD >= 400) {
    lastLCD = millis();
    char line[32];
    if (validTemp(tempC)) snprintf(line, sizeof(line), "T:%5.1f SP:%4.1f", tempC, setpoint);
    else snprintf(line, sizeof(line), "DS18B20: CHO/LOI");
    lcdLine(0, line);
    if (pwmReady) snprintf(line, sizeof(line), "PID PWM:%5.1f%%", output * 100 / 255);
    else snprintf(line, sizeof(line), "LOI PWM: TAT");
    lcdLine(1, line);
  }
}
