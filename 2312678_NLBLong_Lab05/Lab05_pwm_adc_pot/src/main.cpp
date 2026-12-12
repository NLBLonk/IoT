/*
 * LAB 05 - PWM (LEDC) điều chỉnh độ sáng LED + đọc ADC biến trở
 * Biến trở: GPIO1 (ADC1). LED: GPIO17. Nút GPIO4: chuyển chế độ MANUAL <-> AUTO FADE.
 * Lưu ý: ESP32-S3 + WiFi chỉ dùng được ADC1 (GPIO1..10) -> tập thói quen ngay từ đầu.
 */
#include <Arduino.h>

#define LED_PIN 17
#define POT_PIN 1
#define BTN_PIN 4
#define PWM_CH   0
#define PWM_FREQ 5000
#define PWM_RES  10          // 10 bit: duty 0..1023

bool autoMode = false;
int fadeDuty = 0, fadeStep = 8;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  analogReadResolution(12);              // 0..4095
  ledcSetup(PWM_CH, PWM_FREQ, PWM_RES);  // API Arduino-ESP32 2.x (PlatformIO mặc định)
  ledcAttachPin(LED_PIN, PWM_CH);
  Serial.println("LAB 05 - Xoay bien tro de doi do sang, nhan nut de AUTO FADE");
}

void loop() {
  static int lastBtn = HIGH; static unsigned long lastBtnT = 0;
  int b = digitalRead(BTN_PIN);
  if (b != lastBtn && millis() - lastBtnT > 50) {
    lastBtnT = millis(); lastBtn = b;
    if (b == LOW) { autoMode = !autoMode; Serial.printf("Che do: %s\n", autoMode ? "AUTO FADE" : "MANUAL"); }
  }

  static unsigned long t = 0;
  if (millis() - t < 20) return;
  t = millis();

  int duty;
  if (autoMode) {
    fadeDuty += fadeStep;
    if (fadeDuty >= 1023 || fadeDuty <= 0) { fadeStep = -fadeStep; fadeDuty = constrain(fadeDuty, 0, 1023); }
    duty = fadeDuty;
  } else {
    int raw = analogRead(POT_PIN);
    duty = map(raw, 0, 4095, 0, 1023);
    static unsigned long tp = 0;
    if (millis() - tp > 500) {
      tp = millis();
      Serial.printf("ADC=%4d  V=%.2f V  duty=%4d (%3d%%)\n", raw, raw * 3.3 / 4095.0, duty, duty * 100 / 1023);
    }
  }
  ledcWrite(PWM_CH, duty);
}
