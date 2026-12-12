
/*
 * LAB 05 - BAI TAP MO RONG 2: LOC NHIEU ADC BANG TRUNG BINH TRUOT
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
 * Loc nhieu ADC bang trung binh truot 8 mau.
 * Moi 20 ms doc 1 mau ADC va cap nhat gia tri trung binh.
 * Dung mang vong va tong cac mau de tinh nhanh.
 * ADC 12 bit: 0..4095; PWM 10 bit: 0..1023.
 * Su dung millis(), khong dung delay().
 * Serial dung \r\n de hien thi ket qua.
 */

#include <Arduino.h>

#define LED_PIN 17
#define POT_PIN 1
#define BTN_PIN 4

#define PWM_CH   0
#define PWM_FREQ 5000
#define PWM_RES  10

#define FILTER_SIZE 8

bool autoMode = false;
int fadeDuty = 0, fadeStep = 8;

// Mang luu 8 mau ADC
int adcSamples[FILTER_SIZE] = {0};
unsigned long adcSum = 0;
int sampleIndex = 0;
int sampleCount = 0;

// Ham loc ADC bang trung binh truot
int readFilteredADC(int raw) {
  // Loai bo mau cu
  adcSum -= adcSamples[sampleIndex];

  // Them mau moi
  adcSamples[sampleIndex] = raw;
  adcSum += raw;

  // Chuyen sang vi tri tiep theo
  sampleIndex = (sampleIndex + 1) % FILTER_SIZE;

  // Dem so mau da doc
  if (sampleCount < FILTER_SIZE) {
    sampleCount++;
  }

  // Tinh trung binh cac mau hien co
  return adcSum / sampleCount;
}

void setup() {
  Serial.begin(115200);

  pinMode(BTN_PIN, INPUT_PULLUP);

  analogReadResolution(12);

  ledcSetup(PWM_CH, PWM_FREQ, PWM_RES);
  ledcAttachPin(LED_PIN, PWM_CH);

  Serial.print("LAB 05 - MO RONG 2: LOC ADC 8 MAU\r\n");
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

  // Cap nhat moi 20 ms
  static unsigned long t = 0;

  if (millis() - t < 20) return;
  t = millis();

  // Doc ADC va loc trung binh truot
  int raw = analogRead(POT_PIN);
  int filtered = readFilteredADC(raw);

  int duty;

  if (autoMode) {
    // Che do AUTO FADE nhu bai goc
    fadeDuty += fadeStep;

    if (fadeDuty >= 1023 || fadeDuty <= 0) {
      fadeStep = -fadeStep;
      fadeDuty = constrain(fadeDuty, 0, 1023);
    }

    duty = fadeDuty;

  } else {
    // Su dung ADC sau loc de dieu khien PWM
    duty = map(filtered, 0, 4095, 0, 1023);

    // In ket qua moi 500 ms
    static unsigned long tp = 0;

    if (millis() - tp > 500) {
      tp = millis();

      Serial.printf(
        "ADC=%4d  AVG=%4d  V=%.2f V  duty=%4d (%3d%%)\r\n",
        raw,
        filtered,
        filtered * 3.3 / 4095.0,
        duty,
        duty * 100 / 1023
      );
    }
  }

  // Xuat PWM ra LED
  ledcWrite(PWM_CH, duty);
}
