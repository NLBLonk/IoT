/*
 * LAB 24 - Bai tap mo rong 2: phat hien roi tu do.
 * |a| = sqrt(ax^2 + ay^2 + az^2) (m/s^2).
 * Roi tu do khi |a| < 0.30g lien tuc >= 150 ms;
 * hoi phuc khi |a| > 0.50g, chong lap trang thai.
 */
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_MPU6050 mpu;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);

const float G_MS2 = 9.80665f;
const float FREE_FALL_ON_G = 0.30f;
const float FREE_FALL_OFF_G = 0.50f;
const uint32_t MIN_FREE_FALL_MS = 150;

bool freeFall = false;
uint32_t lowSinceMs = 0, lastPrintMs = 0;
uint32_t freeFallCount = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(41, 40);
  if (!mpu.begin(0x68, &Wire)) {
    Serial.println("Khong tim thay MPU6050");
    while (true) delay(1000);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Khong tim thay OLED 0x3C");
    while (true) delay(1000);
  }
  oled.setTextColor(SSD1306_WHITE);
  Serial.println("LAB24 MR2 - Phat hien roi tu do theo |a|");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float norm = sqrtf(a.acceleration.x * a.acceleration.x +
                     a.acceleration.y * a.acceleration.y +
                     a.acceleration.z * a.acceleration.z);
  float gForce = norm / G_MS2;
  uint32_t now = millis();

  if (!freeFall) {
    if (gForce < FREE_FALL_ON_G) {
      if (lowSinceMs == 0) lowSinceMs = now;
      if (now - lowSinceMs >= MIN_FREE_FALL_MS) {
        freeFall = true;
        freeFallCount++;
        Serial.printf("CANH BAO ROI TU DO #%lu\r\n", (unsigned long)freeFallCount);
      }
    } else {
      lowSinceMs = 0;
    }
  } else if (gForce > FREE_FALL_OFF_G) {
    freeFall = false;
    lowSinceMs = 0;
    Serial.println("Da tro lai trang thai binh thuong");
  }

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);  oled.print("MPU6050 - |a|");
  oled.setCursor(0, 15); oled.printf("a: %5.2f m/s2", norm);
  oled.setCursor(0, 27); oled.printf("g: %5.2f g", gForce);
  oled.setCursor(0, 40); oled.printf("So lan: %lu", (unsigned long)freeFallCount);
  oled.setCursor(0, 54);
  if (freeFall) oled.print("!!! ROI TU DO !!!");
  else if (lowSinceMs != 0) oled.print("DANG KIEM TRA...");
  else oled.print("BINH THUONG");
  oled.display();

  if (now - lastPrintMs >= 250) {
    lastPrintMs = now;
    Serial.printf("|a|:%5.2f m/s2 (%.2fg) | %s | dem:%lu\r\n",
                  norm, gForce, freeFall ? "ROI TU DO" : "BINH THUONG",
                  (unsigned long)freeFallCount);
  }
  delay(30);
}
