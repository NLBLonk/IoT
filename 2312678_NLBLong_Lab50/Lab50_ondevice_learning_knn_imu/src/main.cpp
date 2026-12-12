/*
 * LAB 50 - Học máy NGAY TRÊN THIẾT BỊ (on-device learning): k-NN nhận dạng tư thế bằng MPU6050
 * MPU6050 + OLED (I2C) | BTN1 GPIO4: ghi 1 mẫu cho lớp đang chọn | BTN2 GPIO5: đổi lớp
 * BTN3 GPIO6: nhấn = lưu dataset vào flash, giữ 2 s = xoá dataset | Buzzer GPIO18
 * Đặc trưng: trung bình ax, ay, az và độ lệch chuẩn |a| trong cửa sổ 25 mẫu (0.5 s).
 * Không cần máy tính: thu dữ liệu, "huấn luyện" (ghi nhớ) và dự đoán đều chạy trên ESP32.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

const int BTN[3] = {4, 5, 6};
#define BUZZER 18
const int N_CLASS = 4, MAX_SAMPLES = 60, N_FEAT = 4, K = 3, WIN = 25;
const char* CLASS_NAME[N_CLASS] = {"Nam phang", "Nghieng trai", "Nghieng phai", "Dung dung"};

Adafruit_MPU6050 mpu;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Preferences prefs;

struct Sample { float f[N_FEAT]; uint8_t label; };
Sample data[MAX_SAMPLES]; int nData = 0;
int curClass = 0;
float feat[N_FEAT]; bool featReady = false;

// ---------- trích đặc trưng trên cửa sổ trượt ----------
void updateFeatures() {
  static float ax[WIN], ay[WIN], az[WIN]; static int i = 0, n = 0;
  sensors_event_t a, g, t; mpu.getEvent(&a, &g, &t);
  ax[i] = a.acceleration.x; ay[i] = a.acceleration.y; az[i] = a.acceleration.z;
  i = (i + 1) % WIN; if (n < WIN) n++;
  if (n < WIN) return;
  float sx = 0, sy = 0, sz = 0, sm = 0, sm2 = 0;
  for (int k = 0; k < WIN; k++) {
    sx += ax[k]; sy += ay[k]; sz += az[k];
    float m = sqrtf(ax[k] * ax[k] + ay[k] * ay[k] + az[k] * az[k]); sm += m; sm2 += m * m;
  }
  feat[0] = sx / WIN / 9.81f; feat[1] = sy / WIN / 9.81f; feat[2] = sz / WIN / 9.81f;   // đơn vị g
  float mean = sm / WIN; feat[3] = sqrtf(max(0.0f, sm2 / WIN - mean * mean)) / 9.81f;
  featReady = true;
}

// ---------- k-NN ----------
float dist2(const float* a, const float* b) { float s = 0; for (int i = 0; i < N_FEAT; i++) s += (a[i] - b[i]) * (a[i] - b[i]); return s; }

int knn(const float* x, float& conf, float& nearest) {
  if (nData == 0) { conf = 0; nearest = 1e9; return -1; }
  int idx[K]; float d[K];
  for (int k = 0; k < K; k++) { idx[k] = -1; d[k] = 1e9; }
  for (int s = 0; s < nData; s++) {                 // giữ K láng giềng gần nhất (chèn có thứ tự)
    float ds = dist2(x, data[s].f);
    for (int k = 0; k < K; k++) if (ds < d[k]) {
      for (int m = K - 1; m > k; m--) { d[m] = d[m - 1]; idx[m] = idx[m - 1]; }
      d[k] = ds; idx[k] = s; break;
    }
  }
  int votes[N_CLASS] = {0}, used = 0;
  for (int k = 0; k < K; k++) if (idx[k] >= 0) { votes[data[idx[k]].label]++; used++; }
  int best = 0; for (int c = 1; c < N_CLASS; c++) if (votes[c] > votes[best]) best = c;
  conf = (float)votes[best] / used; nearest = sqrtf(d[0]);
  return best;
}

// ---------- lưu / nạp dataset ----------
void saveData() {
  prefs.begin("knn", false); prefs.putInt("n", nData); prefs.putBytes("d", data, sizeof(Sample) * nData); prefs.end();
}
void loadData() {
  prefs.begin("knn", true);
  nData = constrain(prefs.getInt("n", 0), 0, MAX_SAMPLES);
  if (nData) prefs.getBytes("d", data, sizeof(Sample) * nData);
  prefs.end();
}

bool edge(int i) {
  static int last[3] = {HIGH, HIGH, HIGH}; static unsigned long t[3];
  int r = digitalRead(BTN[i]);
  if (r != last[i] && millis() - t[i] > 40) { t[i] = millis(); last[i] = r; return r == LOW; }
  return false;
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) pinMode(BTN[i], INPUT_PULLUP);
  Wire.begin(41, 40);
  if (!mpu.begin(0x68, &Wire)) { Serial.println("MPU6050 loi"); while (true) delay(1000); }
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C); oled.setTextColor(SSD1306_WHITE);
  loadData();
  Serial.printf("Nap %d mau tu flash\n", nData);
}

void loop() {
  static unsigned long ts = 0;
  if (millis() - ts >= 20) { ts = millis(); updateFeatures(); }   // 50 Hz

  if (edge(1)) { curClass = (curClass + 1) % N_CLASS; tone(BUZZER, 900, 40); }
  if (edge(0) && featReady) {
    if (nData < MAX_SAMPLES) {
      memcpy(data[nData].f, feat, sizeof(feat)); data[nData].label = curClass; nData++;
      tone(BUZZER, 1600, 60);
      Serial.printf("Mau #%d lop '%s': %.2f %.2f %.2f %.3f\n", nData, CLASS_NAME[curClass], feat[0], feat[1], feat[2], feat[3]);
    } else { tone(BUZZER, 300, 300); Serial.println("Dataset day!"); }
  }
  static unsigned long p3 = 0;
  if (edge(2)) p3 = millis();
  if (p3 && digitalRead(BTN[2]) == LOW && millis() - p3 > 2000) { nData = 0; saveData(); p3 = 0; tone(BUZZER, 400, 400); Serial.println("Da xoa dataset"); }
  if (p3 && digitalRead(BTN[2]) == HIGH) { saveData(); p3 = 0; tone(BUZZER, 2000, 100); Serial.printf("Da luu %d mau\n", nData); }

  static unsigned long td = 0;
  if (millis() - td < 150 || !featReady) return;
  td = millis();
  float conf, nearest;
  int pred = knn(feat, conf, nearest);
  bool unknown = pred < 0 || nearest > 0.35;            // quá xa mọi mẫu đã học -> "không rõ"
  int count[N_CLASS] = {0}; for (int s = 0; s < nData; s++) count[data[s].label]++;

  oled.clearDisplay(); oled.setTextSize(1);
  oled.setCursor(0, 0); oled.printf("Lop ghi: %s", CLASS_NAME[curClass]);
  oled.setCursor(0, 10); oled.printf("Mau: %d/%d/%d/%d", count[0], count[1], count[2], count[3]);
  oled.drawFastHLine(0, 20, 128, SSD1306_WHITE);
  oled.setCursor(0, 24); oled.print("Du doan (k-NN, k=3):");
  oled.setTextSize(unknown ? 1 : 1); oled.setCursor(0, 36);
  if (unknown) oled.print(nData ? "?? Khong ro" : "Chua co du lieu");
  else { oled.setTextSize(2); oled.print(CLASS_NAME[pred]); }
  oled.setTextSize(1); oled.setCursor(0, 56); oled.printf("tin cay %d%% d=%.2f", (int)(conf * 100), nearest);
  oled.display();
}
