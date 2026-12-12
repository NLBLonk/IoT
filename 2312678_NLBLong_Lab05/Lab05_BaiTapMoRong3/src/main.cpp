
/*
 * LAB 05 - BAI TAP MO RONG 3: SO SANH PWM 8/10/13 BIT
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
 * Nhap 8, 10 hoac 13 tren Serial de doi do phan giai PWM.
 * PWM 8 bit: duty 0..255.
 * PWM 10 bit: duty 0..1023.
 * PWM 13 bit: duty 0..8191.
 *
 * Tan so PWM giu nguyen 2000 Hz.
 * ADC 12 bit: 0..4095.
 * Su dung millis(), khong dung delay().
 * Serial dung \r\n de hien thi ket qua.
 */

#include <Arduino.h>

#define LED_PIN 17
#define POT_PIN 1
#define BTN_PIN 4

#define PWM_CH   0
#define PWM_FREQ 2000

int pwmRes = 10;
int pwmMax = 1023;

bool autoMode = false;
int fadeDuty = 0, fadeStep = 8;

// Bo dem ky tu lenh Serial
char command[8];
int commandLen = 0;

// Thay doi do phan giai PWM
void setResolution(int bits) {
  if (bits != 8 && bits != 10 && bits != 13) {
    Serial.print("Chi ho tro PWM 8, 10, 13 bit\r\n");
    return;
  }

  // Cau hinh lai kenh LEDC
  double freq = ledcSetup(PWM_CH, PWM_FREQ, bits);

  if (freq <= 0) {
    Serial.print("Loi cau hinh PWM\r\n");
    return;
  }

  pwmRes = bits;
  pwmMax = (1 << pwmRes) - 1;

  Serial.printf(
    "\r\n==> PWM %d BIT | MAX DUTY = %d\r\n",
    pwmRes, pwmMax
  );
}

// Doc lenh tu Serial khong chan chuong trinh
void readSerialCommand() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\r' || c == '\n') {
      if (commandLen > 0) {
        command[commandLen] = '\0';

        int bits = atoi(command);
        setResolution(bits);

        commandLen = 0;
      }
    } else if (c >= '0' && c <= '9') {
      if (commandLen < 7) {
        command[commandLen++] = c;
      } else {
        commandLen = 0;
      }
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(BTN_PIN, INPUT_PULLUP);
  analogReadResolution(12);

  // PWM mac dinh 10 bit
  ledcSetup(PWM_CH, PWM_FREQ, pwmRes);
  ledcAttachPin(LED_PIN, PWM_CH);

  Serial.print("LAB 05 - MO RONG 3: PWM 8/10/13 BIT\r\n");
  Serial.print("Nhap 8, 10 hoac 13 de doi PWM\r\n");
  Serial.print("Nhan MODE de chuyen MANUAL / AUTO FADE\r\n");

  Serial.printf("PWM mac dinh: %d bit\r\n", pwmRes);
}

void loop() {
  // Doc lenh thay doi PWM
  readSerialCommand();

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
    // AUTO FADE theo thang chuan 10 bit
    fadeDuty += fadeStep;

    if (fadeDuty >= 1023 || fadeDuty <= 0) {
      fadeStep = -fadeStep;
      fadeDuty = constrain(fadeDuty, 0, 1023);
    }

    // Quy doi sang do phan giai hien tai
    duty = map(fadeDuty, 0, 1023, 0, pwmMax);

  } else {
    // Doc ADC tu bien tro
    int raw = analogRead(POT_PIN);

    // Chuyen ADC 12 bit sang PWM 8/10/13 bit
    duty = map(raw, 0, 4095, 0, pwmMax);

    // In ket qua moi 500 ms
    static unsigned long tp = 0;

    if (millis() - tp > 500) {
      tp = millis();

      Serial.printf(
        "PWM=%2d bit  ADC=%4d  V=%.2f V  duty=%4d/%4d (%3d%%)\r\n",
        pwmRes,
        raw,
        raw * 3.3 / 4095.0,
        duty,
        pwmMax,
        duty * 100 / pwmMax
      );
    }
  }

  // Xuat PWM ra LED
  ledcWrite(PWM_CH, duty);
}
