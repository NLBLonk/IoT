/* LAB 22 - BAI CHINH: HC-SR04 - cam bien lui xe.
 * Da sua loi tone()/noTone() -> LEDC duoc khoi tao dung.
 * Giu dung so do chan va cac moc 10/100 cm cua de bai.
 */
#include "lab22_common.h"

LiquidCrystal_I2C lcd(0x27, 16, 2);
Lab22Alarm alarm22;
float distanceCm = -1.0f;
uint32_t lastMeasure = 0;
uint32_t lastDisplay = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);
  alarm22.begin();
  Wire.begin(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
  lcdLine(lcd, 0, "LAB22 LUI XE");
  lcdLine(lcd, 1, "Khoi dong...");
  Serial.print("LAB22 BAI CHINH - HC-SR04\r\n");
}

void loop() {
  uint32_t now = millis();
  if (now - lastMeasure >= 100U) {
    lastMeasure = now;
    distanceCm = echoToCm(readEchoMicroseconds());
  }
  alarm22.parking(distanceCm);
  if (now - lastDisplay >= 350U) {
    lastDisplay = now;
    if (distanceCm <= 0.0f) {
      lcdLine(lcd, 0, "Ngoai tam do");
      lcdBars(lcd, 1, 0);
      Serial.print("Khong co ECHO (timeout) | Coi=TAT\r\n");
    } else {
      char line[17];
      snprintf(line, sizeof(line), "Cach:%6.1f cm", distanceCm);
      lcdLine(lcd, 0, line);
      const int bars = 16 - (int)(distanceCm / 12.5f);
      lcdBars(lcd, 1, bars);
      const char* mode = distanceCm < 10.0f ? "LIEN TUC" :
                         distanceCm < 100.0f ? "NGAT QUANG" : "TAT";
      Serial.printf("Khoang cach: %.1f cm | Coi: %s\r\n", distanceCm, mode);
    }
  }
}
