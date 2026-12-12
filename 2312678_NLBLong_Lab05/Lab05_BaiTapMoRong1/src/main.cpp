
/*
 * LAB 05 - BAI TAP MO RONG 1: HIEU CHINH GAMMA 2.2
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 *
 * Bien tro: GPIO1 (ADC1), VCC noi 3V3, GND noi GND.
 * LED do: GPIO17, qua dien tro 220 ohm, chan am noi GND.
 * Nut MODE: GPIO4 (INPUT_PULLUP), chan con lai noi GND.
 *
 * MANUAL: xoay bien tro de dieu chinh do sang LED.
 * AUTO FADE: LED tu dong sang dan va toi dan.
 * Nhan MODE de chuyen doi giua hai che do.
 *
 * Su dung Gamma Correction voi gamma = 2.2.
 * Cong thuc: duty = pow(x, 2.2) * 1023.
 * ADC 12 bit: 0..4095; PWM 10 bit: 0..1023.
 * Su dung millis(), khong dung delay().
 * Serial dung \r\n de hien thi ket qua.
 */

#include <Arduino.h>
#include <math.h>

#define LED_PIN  17
#define POT_PIN  1
#define BTN_PIN  4

#define PWM_CH   0
#define PWM_FREQ 5000
#define PWM_RES  10

const float GAMMA = 2.2f;
const int PWM_MAX = 1023;

bool autoMode = false;
int fadeDuty = 0, fadeStep = 8;

// Ham hieu chinh Gamma
int gammaCorrect(int value) {
  float x = constrain(value, 0, PWM_MAX) / 1023.0f;
  return (int)(powf(x, GAMMA) * PWM_MAX + 0.5f);
}

void setup() {
  Serial.begin(115200);

  pinMode(BTN_PIN, INPUT_PULLUP);

  analogReadResolution(12);

  ledcSetup(PWM_CH, PWM_FREQ, PWM_RES);
  ledcAttachPin(LED_PIN, PWM_CH);

  Serial.print("LAB 05 - MO RONG 1: GAMMA 2.2\r\n");
  Serial.print("Xoay bien tro hoac nhan MODE de AUTO FADE\r\n");
}

void loop() {
  // Xu ly nut MODE
  static int lastBtn = HIGH;
  static unsigned long lastBtnT = 0;

  int b = digitalRead(BTN_PIN);

  if (b != lastBtn && millis() - lastBtnT > 50) {
    lastBtnT = millis();
    lastBtn = b;

    if (b == LOW) {
      autoMode = !autoMode;

      Serial.printf("Che do: %s\r\n",
                    autoMode ? "AUTO FADE" : "MANUAL");
    }
  }

  // Cap nhat PWM moi 20 ms
  static unsigned long t = 0;

  if (millis() - t < 20) return;
  t = millis();

  int duty;

  if (autoMode) {
    // Tang giam do sang tu dong
    fadeDuty += fadeStep;

    if (fadeDuty >= PWM_MAX || fadeDuty <= 0) {
      fadeStep = -fadeStep;
      fadeDuty = constrain(fadeDuty, 0, PWM_MAX);
    }

    // Ap dung Gamma cho AUTO FADE
    duty = gammaCorrect(fadeDuty);

  } else {
    // Doc ADC tu bien tro
    int raw = analogRead(POT_PIN);

    // Chuyen ADC 12 bit sang PWM 10 bit
    int linearDuty = map(raw, 0, 4095, 0, PWM_MAX);

    // Ap dung Gamma 2.2
    duty = gammaCorrect(linearDuty);

    // In ket qua moi 500 ms
    static unsigned long tp = 0;

    if (millis() - tp > 500) {
      tp = millis();

      Serial.printf(
        "ADC=%4d  V=%.2f V  Gamma Duty=%4d (%3d%%)\r\n",
        raw,
        raw * 3.3 / 4095.0,
        duty,
        duty * 100 / PWM_MAX
      );
    }
  }

  // Xuat PWM ra LED
  ledcWrite(PWM_CH, duty);
}
