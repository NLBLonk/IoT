/*
 * LAB 30 - Bài tập mở rộng 3: joystick điều khiển servo pan-tilt.
 * Thêm PAN GPIO16 và TILT GPIO17; servo dùng 5V, chung GND.
 * Giữ joystick để quay dần, thả để giữ góc; nhấn SEL về 90°/90°.
 * PWM LEDC 50 Hz, 14 bit; không cần thư viện servo bổ sung.
 * VERT/HORZ/SEL: GPIO1/2/4; OLED SDA/SCL: 41/40. Buzzer 18 giữ nguyên.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

constexpr int VERT_PIN = 1, HORZ_PIN = 2, SEL_PIN = 4, BUZZER = 18;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
int cx = 2048, cy = 2048;
bool ready = false;

// Chuẩn hoá hai trục, loại rung trong vùng chết ±8% quanh tâm đo được.
float axis(int raw, int center) {
  float v = (raw - center) / 2048.0f;
  return fabsf(v) < 0.08f ? 0.0f : constrain(v, -1.0f, 1.0f);
}

// Chỉ phát một sự kiện khi nhấn ổn định 50 ms, kể cả khi giữ nút lâu.
bool selectPressed(uint32_t now) {
  static int lastRaw = HIGH, stable = HIGH;
  static uint32_t changedAt = 0;
  int raw = digitalRead(SEL_PIN);
  if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
  if (raw != stable && uint32_t(now - changedAt) >= 50) {
    stable = raw;
    return stable == LOW;
  }
  return false;
}

bool setupHardware() {
  Serial.begin(115200);
  pinMode(SEL_PIN, INPUT_PULLUP);
  pinMode(HORZ_PIN, INPUT); pinMode(VERT_PIN, INPUT);
  pinMode(BUZZER, OUTPUT); digitalWrite(BUZZER, LOW);
  analogReadResolution(12);
  // Để joystick ở giữa khi khởi động; lấy trung bình để bù lệch tâm.
  long sx = 0, sy = 0;
  for (int i = 0; i < 16; ++i) {
    sx += analogRead(HORZ_PIN); sy += analogRead(VERT_PIN);
  }
  cx = sx / 16; cy = sy / 16;
  Wire.begin(41, 40);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Khong khoi tao duoc OLED!"); return false;
  }
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1); oled.setTextWrap(false);
  return true;
}

#include <esp_arduino_version.h>
constexpr int PAN_PIN = 16, TILT_PIN = 17, PAN_CH = 2, TILT_CH = 3;
constexpr uint32_t PWM_HZ = 50, PWM_BITS = 14, PWM_PERIOD_US = 20000;
constexpr uint32_t PWM_MAX = (1UL << PWM_BITS) - 1;
// Khoảng xung phù hợp ví dụ servo của Wokwi: 0° ~500 us, 180° ~2400 us.
constexpr int MIN_US = 500, MAX_US = 2400;
float panAngle = 90, tiltAngle = 90;
uint32_t controlMs = 0, frameMs = 0;
bool pwmReady = false;

uint32_t angleDuty(float angle) {
  float pulse = MIN_US + constrain(angle, 0.0f, 180.0f) * (MAX_US - MIN_US) / 180.0f;
  return uint32_t(pulse * PWM_MAX / PWM_PERIOD_US + 0.5f);
}

bool setupPwm() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  bool panOk = ledcAttachChannel(PAN_PIN, PWM_HZ, PWM_BITS, PAN_CH);
  bool tiltOk = ledcAttachChannel(TILT_PIN, PWM_HZ, PWM_BITS, TILT_CH);
  return panOk && tiltOk;
#else
  double panHz = ledcSetup(PAN_CH, PWM_HZ, PWM_BITS);
  double tiltHz = ledcSetup(TILT_CH, PWM_HZ, PWM_BITS);
  if (panHz == 0 || tiltHz == 0) return false;
  ledcAttachPin(PAN_PIN, PAN_CH); ledcAttachPin(TILT_PIN, TILT_CH);
  return true;
#endif
}

void writeServos() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteChannel(PAN_CH, angleDuty(panAngle));
  ledcWriteChannel(TILT_CH, angleDuty(tiltAngle));
#else
  ledcWrite(PAN_CH, angleDuty(panAngle));
  ledcWrite(TILT_CH, angleDuty(tiltAngle));
#endif
}

void render() {
  oled.clearDisplay(); oled.setTextSize(1); oled.setCursor(0, 0); oled.print("JOYSTICK PAN-TILT");
  if (!pwmReady) {
    oled.setCursor(0, 24); oled.print("Loi khoi tao PWM");
  } else {
    oled.setTextSize(2); oled.setCursor(0, 16); oled.printf("PAN :%3d", int(panAngle + 0.5f));
    oled.setCursor(0, 36); oled.printf("TILT:%3d", int(tiltAngle + 0.5f));
    oled.setTextSize(1); oled.setCursor(0, 56); oled.print("SEL: ve giua 90/90");
  }
  oled.display();
}

void setup() {
  ready = setupHardware(); if (!ready) return;
  pwmReady = setupPwm();
  if (pwmReady) writeServos();
  else Serial.println("Khong khoi tao duoc PWM servo!");
  controlMs = frameMs = millis(); render();
}

void loop() {
  if (!ready || !pwmReady) return;
  uint32_t now = millis();
  if (selectPressed(now)) {
    panAngle = tiltAngle = 90; writeServos();
    controlMs = now;  // Không cộng chuyển động ngay trong lần nhấn về giữa.
  }
  if (uint32_t(now - controlMs) >= 20) {
    controlMs = now;
    // Mỗi 20 ms đổi tối đa 2°; tại tâm, góc hiện tại được giữ nguyên.
    panAngle = constrain(panAngle - axis(analogRead(HORZ_PIN), cx) * 2, 0.0f, 180.0f);
    tiltAngle = constrain(tiltAngle - axis(analogRead(VERT_PIN), cy) * 2, 0.0f, 180.0f);
    writeServos();
  }
  if (uint32_t(now - frameMs) >= 100) { frameMs = now; render(); }
}
