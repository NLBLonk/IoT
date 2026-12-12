/* LAB 22 - MO RONG 1: Loc trung vi 5 lan do HC-SR04.
 * Loai bo doc sai dot bien, can >=3/5 mau hop le.
 */
#include "lab22_common.h"

LiquidCrystal_I2C lcd(0x27, 16, 2);
Lab22Alarm alarm22;
float buffer[5] = {-1, -1, -1, -1, -1};
uint8_t sampleIndex = 0;
float medianCm = -1.0f;
uint32_t lastMeasure = 0;
uint32_t lastDisplay = 0;

float medianFive(const float values[5]) {
  float valid[5];
  uint8_t n = 0;
  for (uint8_t i = 0; i < 5; ++i) {
    if (values[i] > 0.0f) valid[n++] = values[i];
  }
  if (n < 3) return -1.0f;
  for (uint8_t i = 1; i < n; ++i) {
    float current = valid[i];
    int j = i - 1;
    while (j >= 0 && valid[j] > current) {
      valid[j + 1] = valid[j];
      --j;
    }
    valid[j + 1] = current;
  }
  return valid[n / 2];
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);
  alarm22.begin();
  Wire.begin(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
  lcdLine(lcd, 0, "MEDIAN 5 MAU");
  lcdLine(lcd, 1, "Dang do...");
  Serial.print("LAB22 MR1 - Loc trung vi 5 lan do\r\n");
}

void loop() {
  uint32_t now = millis();
  if (now - lastMeasure >= 70U) {
    lastMeasure = now;
    buffer[sampleIndex++] = echoToCm(readEchoMicroseconds());
    if (sampleIndex == 5) {
      medianCm = medianFive(buffer);
      sampleIndex = 0;
      if (medianCm < 0) Serial.print("Median5: NGOAI TAM DO\r\n");
      else Serial.printf("Median5: %.1f cm | Mau cuoi: %.1f cm\r\n",
                         medianCm, buffer[4]);
    }
  }
  alarm22.parking(medianCm);
  if (now - lastDisplay >= 350U) {
    lastDisplay = now;
    if (medianCm <= 0.0f) {
      lcdLine(lcd, 0, "M5: Ngoai tam");
      lcdBars(lcd, 1, 0);
    } else {
      char line[17];
      snprintf(line, sizeof(line), "M5: %6.1f cm", medianCm);
      lcdLine(lcd, 0, line);
      lcdBars(lcd, 1, 16 - (int)(medianCm / 12.5f));
    }
  }
}
