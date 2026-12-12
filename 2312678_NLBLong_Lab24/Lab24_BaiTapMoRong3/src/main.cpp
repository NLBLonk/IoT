/*
 * LAB 24 - Bai tap mo rong 3: dem buoc don gian bang nguong |a|.
 * Khi |a| tu duoi 1.08g vuot 1.18g: +1 buoc.
 * Can tro lai duoi 1.08g moi cho dem tiep, thoi gian cach >= 300ms.
 * Chi la mo phong nguong, khong phai thuat toan dem buoc thuc te.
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
const float STEP_ON_G = 1.18f;
const float STEP_OFF_G = 1.08f;
const uint32_t MIN_STEP_INTERVAL_MS = 300;
uint32_t steps = 0, lastStepMs = 0, lastPrintMs = 0;
bool armed = true;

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
  Serial.println("LAB24 MR3 - Dem buoc don gian theo |a|");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  const float norm = sqrtf(a.acceleration.x * a.acceleration.x +
                           a.acceleration.y * a.acceleration.y +
                           a.acceleration.z * a.acceleration.z);
  const float gForce = norm / G_MS2;
  const uint32_t now = millis();

  if (gForce <= STEP_OFF_G) {
    armed = true;
  } else if (armed && gForce >= STEP_ON_G) {
    // Khoa ngay tu canh vuot nguong, du chua du 300ms de dem.
    armed = false;
    if (steps == 0 || now - lastStepMs >= MIN_STEP_INTERVAL_MS) {
      ++steps;
      lastStepMs = now;
      Serial.printf("PHAT HIEN BUOC %lu |a|=%.2fg\r\n",
                    (unsigned long)steps, gForce);
    }
  }

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);  oled.print("MPU6050 DEM BUOC");
  oled.setTextSize(2);
  oled.setCursor(0, 15); oled.printf("%lu", (unsigned long)steps);
  oled.setTextSize(1);
  oled.setCursor(0, 41); oled.printf("|a|: %.2f g", gForce);
  oled.setCursor(0, 54);
  oled.print((now - lastStepMs < 250 && steps > 0) ? "BUOC!" :
             (armed ? "SAN SANG" : "CHO HA GIA TOC"));
  oled.display();

  if (now - lastPrintMs >= 300) {
    lastPrintMs = now;
    Serial.printf("|a|:%.2fg | steps:%lu | %s\r\n",
                  gForce, (unsigned long)steps, armed ? "SAN SANG" : "CHO HA");
  }
  delay(30);
}
