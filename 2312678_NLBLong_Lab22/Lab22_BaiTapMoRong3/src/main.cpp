/* LAB 22 - MO RONG 3: Do muc nuoc bon bang HC-SR04.
 * Gia dinh HC-SR04 nam tren dinh bon, huong xuong mat nuoc.
 * Bon cao 120cm: %day = clamp((H - d)*100/H, 0, 100).
 */
#include "lab22_common.h"

static const float TANK_HEIGHT_CM = 120.0f;
LiquidCrystal_I2C lcd(0x27, 16, 2);
Lab22Alarm alarm22;
float distanceCm = -1.0f;
float fillPercent = -1.0f;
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
  lcdLine(lcd, 0, "MUC NUOC BON");
  lcdLine(lcd, 1, "Dang do...");
  Serial.printf("LAB22 MR3 - Chieu cao bon: %.1f cm\r\n", TANK_HEIGHT_CM);
}

void loop() {
  uint32_t now = millis();
  if (now - lastMeasure >= 120U) {
    lastMeasure = now;
    distanceCm = echoToCm(readEchoMicroseconds());
    fillPercent = distanceCm > 0.0f ?
      (TANK_HEIGHT_CM - distanceCm) * 100.0f / TANK_HEIGHT_CM : -1.0f;
    if (fillPercent >= 0.0f) {
      if (fillPercent > 100.0f) fillPercent = 100.0f;
    } else if (distanceCm > 0.0f) {
      fillPercent = 0.0f; // Mat nuoc thap hon day bon.
    }
  }
  alarm22.waterLevel(fillPercent);
  if (now - lastDisplay >= 450U) {
    lastDisplay = now;
    char line[17];
    if (fillPercent < 0.0f) {
      lcdLine(lcd, 0, "Khong co ECHO");
      lcdBars(lcd, 1, 0);
      Serial.print("Khong co echo, chua xac dinh muc nuoc\r\n");
    } else {
      snprintf(line, sizeof(line), "Day: %5.1f %%", fillPercent);
      lcdLine(lcd, 0, line);
      lcdBars(lcd, 1, (int)(fillPercent * 16.0f / 100.0f + 0.5f));
      Serial.printf("Khoang cach: %.1f cm | Chieu cao bon: %.1f cm | Day: %.1f %%\r\n",
                    distanceCm, TANK_HEIGHT_CM, fillPercent);
    }
  }
}
