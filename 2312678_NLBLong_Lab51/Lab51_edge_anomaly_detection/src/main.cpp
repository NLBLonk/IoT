/*
 * LAB 51 - Phát hiện bất thường tại biên (edge anomaly detection) không cần mô hình huấn luyện trước
 * NTC GPIO2 (nhiệt độ) | MQ-2 AOUT GPIO9 (khí) | Biến trở GPIO1 (giả lập "độ rung" động cơ)
 * LED GPIO17 | Buzzer GPIO18 | LCD1602 | Nút GPIO4: học lại (reset thống kê)
 * Thuật toán: với mỗi kênh, ước lượng trung bình & phương sai trượt hàm mũ (EWMA),
 * điểm z = |x - mu| / sigma. Bất thường khi z > 4 liên tiếp 3 mẫu. Không cập nhật mô hình bằng mẫu bất thường.
 * In định dạng Serial Plotter: ten:giatri
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

#define NTC_PIN 2
#define GAS_PIN 9
#define VIB_PIN 1
#define LED_PIN 17
#define BUZZER 18
#define BTN_PIN 4
LiquidCrystal_I2C lcd(0x27, 16, 2);

struct Detector {
  const char* name; float alpha; float zTh; float minStd;
  float mu = 0, var = 0; int n = 0, streak = 0; bool anomaly = false; float z = 0;
  Detector(const char* nm, float a, float zt, float ms) : name(nm), alpha(a), zTh(zt), minStd(ms) {}
  void reset() { mu = 0; var = 0; n = 0; streak = 0; anomaly = false; }
  void update(float x) {
    if (n < 30) {                                    // khởi động: trung bình cộng thông thường (Welford)
      n++; float d = x - mu; mu += d / n; var += (d * (x - mu) - var) / n; z = 0; return;
    }
    float sd = max(sqrtf(var), minStd);
    z = fabs(x - mu) / sd;
    streak = z > zTh ? streak + 1 : 0;
    anomaly = streak >= 3;
    if (z < zTh) {                                   // chỉ học từ dữ liệu bình thường
      float d = x - mu; mu += alpha * d; var = (1 - alpha) * (var + alpha * d * d);
    }
  }
};
Detector det[3] = { Detector("temp", 0.02, 4, 0.2), Detector("gas", 0.02, 4, 20), Detector("vib", 0.05, 4, 30) };

float readTemp() {
  float a = constrain(analogRead(NTC_PIN), 1, 4094);
  return 1 / (log(1 / (4095.0 / a - 1)) / 3950 + 1.0 / 298.15) - 273.15;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT); pinMode(BTN_PIN, INPUT_PULLUP);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  lcd.print("Dang hoc 3s...");
}

void loop() {
  if (digitalRead(BTN_PIN) == LOW) { for (auto& d : det) d.reset(); lcd.clear(); lcd.print("Hoc lai..."); delay(300); }
  static unsigned long t = 0;
  if (millis() - t < 100) return;     // 10 Hz
  t = millis();
  float x[3] = { readTemp(), (float)analogRead(GAS_PIN), (float)analogRead(VIB_PIN) };
  bool any = false;
  for (int i = 0; i < 3; i++) { det[i].update(x[i]); any |= det[i].anomaly; }

  digitalWrite(LED_PIN, any);
  if (any) tone(BUZZER, 1800); else noTone(BUZZER);
  Serial.printf("temp:%.2f z_temp:%.1f gas:%.0f z_gas:%.1f vib:%.0f z_vib:%.1f\n",
                x[0], det[0].z, x[1], det[1].z, x[2], det[2].z);

  static unsigned long tl = 0;
  if (millis() - tl > 400) {
    tl = millis();
    lcd.setCursor(0, 0); lcd.printf("z %4.1f %4.1f %4.1f", det[0].z, det[1].z, det[2].z);
    lcd.setCursor(0, 1);
    if (det[0].n < 30) lcd.print("Dang hoc...     ");
    else lcd.printf("N:%s G:%s R:%s  ", det[0].anomaly ? "!!" : "ok", det[1].anomaly ? "!!" : "ok", det[2].anomaly ? "!!" : "ok");
  }
}
