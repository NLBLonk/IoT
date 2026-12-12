/*
 * LAB 24 - MPU6050: gia tốc, con quay, góc nghiêng -> thước thuỷ bọt khí trên OLED
 * MPU6050 (0x68) + OLED (0x3C) cùng bus I2C SDA41/SCL40.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_MPU6050 mpu;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);

void setup() {
  Serial.begin(115200);
  Wire.begin(41, 40);
  if (!mpu.begin(0x68, &Wire)) { Serial.println("Khong tim thay MPU6050"); while (true) delay(1000); }
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.setTextColor(SSD1306_WHITE);
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  // Góc nghiêng tính từ vector trọng trường
  float roll  = atan2(a.acceleration.y, a.acceleration.z) * 180 / PI;
  float pitch = atan2(-a.acceleration.x, sqrt(a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z)) * 180 / PI;

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);  oled.printf("Roll %6.1f", roll);
  oled.setCursor(0, 10); oled.printf("Pitch%6.1f", pitch);
  oled.setCursor(0, 22); oled.printf("ax%5.1f", a.acceleration.x);
  oled.setCursor(0, 32); oled.printf("ay%5.1f", a.acceleration.y);
  oled.setCursor(0, 42); oled.printf("az%5.1f", a.acceleration.z);
  oled.setCursor(0, 54); oled.printf("T %.1fC", temp.temperature);
  // Thước bọt khí: vòng tròn tâm (96,32) bán kính 28
  int cx = 96, cy = 32;
  oled.drawCircle(cx, cy, 28, SSD1306_WHITE); oled.drawCircle(cx, cy, 6, SSD1306_WHITE);
  oled.drawFastHLine(cx - 28, cy, 56, SSD1306_WHITE); oled.drawFastVLine(cx, cy - 28, 56, SSD1306_WHITE);
  int bx = cx + constrain(roll, -45, 45) * 22 / 45;
  int by = cy + constrain(pitch, -45, 45) * 22 / 45;
  oled.fillCircle(bx, by, 4, SSD1306_WHITE);
  if (fabs(roll) < 2 && fabs(pitch) < 2) { oled.setCursor(66, 56); oled.print("CAN BANG"); }
  oled.display();

  static unsigned long t = 0;
  if (millis() - t > 300) {
    t = millis();
    Serial.printf("roll:%.1f pitch:%.1f gx:%.2f gy:%.2f gz:%.2f\n", roll, pitch, g.gyro.x, g.gyro.y, g.gyro.z);
  }
  delay(30);
}
