/*
 * LAB 24 - Bai tap mo rong 1: bo loc bu (complementary filter)
 * MPU6050 0x68 + OLED SSD1306 0x3C chung I2C SDA41 / SCL40.
 * Gia toc: m/s^2 | Gyro Adafruit: rad/s (phai doi sang do/s).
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

const float FILTER_ALPHA = 0.98f;
float rollFiltered = 0.0f, pitchFiltered = 0.0f;
uint32_t previousUs = 0, lastLogMs = 0;

void getAccelAngles(const sensors_event_t& acc, float &roll, float &pitch) {
  float ax = acc.acceleration.x;
  float ay = acc.acceleration.y;
  float az = acc.acceleration.z;
  roll = atan2f(ay, az) * 180.0f / PI;
  pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 180.0f / PI;
}

// Sai so goc xung quanh -180/180: giu goc gan gia tri do nhat.
float nearestAngle(float target, float reference) {
  while (target - reference > 180.0f) target -= 360.0f;
  while (target - reference < -180.0f) target += 360.0f;
  return target;
}

float wrapAngle(float angle) {
  while (angle > 180.0f) angle -= 360.0f;
  while (angle < -180.0f) angle += 360.0f;
  return angle;
}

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

  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);
  getAccelAngles(a, rollFiltered, pitchFiltered);
  previousUs = micros();
  Serial.println("LAB24 MR1 - Loc bu 0.98 Gyro + 0.02 Acc");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  const uint32_t nowUs = micros();
  float dt = (uint32_t)(nowUs - previousUs) * 0.000001f;
  previousUs = nowUs;
  dt = constrain(dt, 0.001f, 0.1f);

  float accRoll, accPitch;
  getAccelAngles(a, accRoll, accPitch);
  const float accNorm = sqrtf(a.acceleration.x * a.acceleration.x +
                              a.acceleration.y * a.acceleration.y +
                              a.acceleration.z * a.acceleration.z);

  // Adafruit Unified Sensor tra g.gyro theo rad/s.
  float rollFromGyro = rollFiltered + g.gyro.x * 180.0f / PI * dt;
  float pitchFromGyro = pitchFiltered + g.gyro.y * 180.0f / PI * dt;
  if (accNorm > 4.0f) {
    accRoll = nearestAngle(accRoll, rollFromGyro);
    accPitch = nearestAngle(accPitch, pitchFromGyro);
    rollFiltered = FILTER_ALPHA * rollFromGyro +
                   (1.0f - FILTER_ALPHA) * accRoll;
    pitchFiltered = FILTER_ALPHA * pitchFromGyro +
                    (1.0f - FILTER_ALPHA) * accPitch;
  } else {
    // Khi gan roi tu do, khong tin goc tinh tu vector gia toc.
    rollFiltered = rollFromGyro;
    pitchFiltered = pitchFromGyro;
  }
  rollFiltered = wrapAngle(rollFiltered);
  pitchFiltered = wrapAngle(pitchFiltered);

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);  oled.print("LOC BU 0.98");
  oled.setCursor(0, 13); oled.printf("R:%5.1f", rollFiltered);
  oled.setCursor(0, 24); oled.printf("P:%5.1f", pitchFiltered);
  oled.setCursor(0, 36); oled.printf("dt:%3.0fms", dt * 1000.0f);
  const int cx = 97, cy = 32;
  oled.drawCircle(cx, cy, 26, SSD1306_WHITE);
  oled.drawFastHLine(cx - 26, cy, 52, SSD1306_WHITE);
  oled.drawFastVLine(cx, cy - 26, 52, SSD1306_WHITE);
  const int bx = cx + (int)(constrain(rollFiltered, -45.0f, 45.0f) * 19.0f / 45.0f);
  const int by = cy + (int)(constrain(pitchFiltered, -45.0f, 45.0f) * 19.0f / 45.0f);
  oled.fillCircle(bx, by, 4, SSD1306_WHITE);
  if (fabsf(rollFiltered) < 2.0f && fabsf(pitchFiltered) < 2.0f) {
    oled.setCursor(60, 56); oled.print("CAN BANG");
  }
  oled.display();

  if (millis() - lastLogMs >= 300) {
    lastLogMs = millis();
    Serial.printf("ACC R:%6.1f P:%6.1f | LOC R:%6.1f P:%6.1f | dt:%.3fs\r\n",
                  accRoll, accPitch, rollFiltered, pitchFiltered, dt);
  }
  delay(30);
}
