/*
 * LAB 50 - BAI TAP MO RONG 2: k-NN + leave-one-out cross-validation tren ESP32
 * MPU6050 + OLED (I2C) | BTN1 GPIO4: ghi 1 mẫu cho lớp đang chọn | BTN2 GPIO5: đổi lớp
 * BTN3 GPIO6: nhấn = lưu dataset vào flash, giữ 2 s = xoá dataset | Buzzer GPIO18
 * Đặc trưng: trung bình ax, ay, az và độ lệch chuẩn |a| trong cửa sổ 25 mẫu (0.5 s).
 * Moi mau lan luot duoc loai khoi tap huan luyen khi du doan chinh no (khong ro ri du lieu).
 * Danh gia LOO tu dong sau REC, khi khoi dong va khi xoa dataset.
 * Ket qua: accuracy + confusion matrix tren Serial, accuracy tren OLED.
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

// excludeIndex = -1 de du doan binh thuong; >=0 de LOAI MAU DANG DANH GIA.
int knnExclude(const float* x, float& conf, float& nearest, int excludeIndex) {
  conf = 0.0f;
  nearest = 1e9f;
  if (nData - (excludeIndex >= 0 ? 1 : 0) <= 0) return -1;
  int idx[K] = {-1, -1, -1};
  float d[K] = {1e9f, 1e9f, 1e9f};
  for (int s = 0; s < nData; s++) {
    if (s == excludeIndex) continue;          // CHONG RO RI DU LIEU LOO
    float ds = dist2(x, data[s].f);
    for (int k = 0; k < K; k++) {
      if (ds < d[k]) {
        for (int m = K - 1; m > k; m--) { d[m] = d[m - 1]; idx[m] = idx[m - 1]; }
        d[k] = ds; idx[k] = s;
        break;
      }
    }
  }
  int votes[N_CLASS] = {}, used = 0;
  for (int k = 0; k < K; k++) {
    if (idx[k] >= 0) { votes[data[idx[k]].label]++; used++; }
  }
  if (!used) return -1;
  int best = 0;
  for (int c = 1; c < N_CLASS; c++) if (votes[c] > votes[best]) best = c;
  conf = static_cast<float>(votes[best]) / used;
  nearest = sqrtf(d[0]);
  return best;
}
int knn(const float* x, float& conf, float& nearest) {
  return knnExclude(x, conf, nearest, -1);
}

struct LOOResult {
  int tested, correct, unknown;
  int confusion[N_CLASS][N_CLASS + 1]; // cot cuoi: "Khong ro"
};
LOOResult loo = {};

void evaluateLOO() {
  loo = {};                                // Moi lan thu lai tren dataset hien tai
  if (nData < 2) {
    Serial.printf("LOO: can it nhat 2 mau, hien co %d\n", nData);
    return;
  }
  for (int s = 0; s < nData; s++) {
    float conf, distance;
    // Chi dung nData - 1 mau con lai (k = min(3, nData - 1)).
    int pred = knnExclude(data[s].f, conf, distance, s);
    if (pred < 0 || distance > 0.35f) pred = -1;
    int actual = data[s].label;
    loo.confusion[actual][pred < 0 ? N_CLASS : pred]++;
    loo.tested++;
    if (pred == actual) loo.correct++;
    if (pred < 0) loo.unknown++;
  }
  Serial.printf("[LOO] %d/%d chinh xac = %.1f%%; Khong ro: %d\n",
                loo.correct, loo.tested, 100.0f * loo.correct / loo.tested, loo.unknown);
  Serial.println("[LOO] Confusion matrix: hang = nhan that; cot = 0 1 2 3 UNKNOWN");
  for (int c = 0; c < N_CLASS; c++) {
    Serial.printf("[LOO] %-13s", CLASS_NAME[c]);
    for (int k = 0; k <= N_CLASS; k++) Serial.printf(" %2d", loo.confusion[c][k]);
    Serial.println();
  }
}

// ---------- lưu / nạp dataset ----------
void saveData() {
  if (!prefs.begin("knn", false)) { Serial.println("NVS: mo that bai"); return; }
  size_t bytes = sizeof(Sample) * static_cast<size_t>(nData);
  // Khong ghi blob 0 byte: xoa blob cu khi nguoi dung giu SAVE.
  bool ok = nData == 0 ? prefs.remove("d") || prefs.getBytesLength("d") == 0
                       : prefs.putBytes("d", data, bytes) == bytes;
  if (ok) prefs.putInt("n", nData);
  prefs.end();
  Serial.println(ok ? "NVS: da luu" : "NVS: luu that bai");
}
void loadData() {
  if (!prefs.begin("knn", true)) { Serial.println("NVS: mo that bai"); return; }
  int count = prefs.getInt("n", 0);
  size_t bytes = count > 0 && count <= MAX_SAMPLES ? sizeof(Sample) * static_cast<size_t>(count) : 0;
  if (count >= 0 && count <= MAX_SAMPLES && prefs.getBytesLength("d") == bytes) {
    if (count == 0 || prefs.getBytes("d", data, bytes) == bytes) nData = count;
    for (int i = 0; i < nData; i++) {
      if (data[i].label >= N_CLASS) { nData = 0; break; }
    }
  } else Serial.println("NVS: dataset khong hop le, bo qua");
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
  evaluateLOO();
}

void loop() {
  static unsigned long ts = 0;
  if (millis() - ts >= 20) { ts = millis(); updateFeatures(); }   // 50 Hz

  if (edge(1)) { curClass = (curClass + 1) % N_CLASS; tone(BUZZER, 900, 40); }
  if (edge(0) && featReady) {
    if (nData < MAX_SAMPLES) {
      memcpy(data[nData].f, feat, sizeof(feat)); data[nData].label = curClass; nData++;
      evaluateLOO();
      tone(BUZZER, 1600, 60);
      Serial.printf("Mau #%d lop '%s': %.2f %.2f %.2f %.3f\n", nData, CLASS_NAME[curClass], feat[0], feat[1], feat[2], feat[3]);
    } else { tone(BUZZER, 300, 300); Serial.println("Dataset day!"); }
  }
  static unsigned long p3 = 0;
  if (edge(2)) p3 = millis();
  if (p3 && digitalRead(BTN[2]) == LOW && millis() - p3 > 2000) { nData = 0; saveData(); evaluateLOO(); p3 = 0; tone(BUZZER, 400, 400); Serial.println("Da xoa dataset"); }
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
  oled.setTextSize(1); oled.setCursor(0, 36);
  if (unknown) oled.print(nData ? "?? Khong ro" : "Chua co du lieu");
  else oled.print(CLASS_NAME[pred]);
  oled.setCursor(0, 46);
  if (loo.tested) oled.printf("LOO: %d/%d = %d%%", loo.correct, loo.tested,
                              (loo.correct * 100) / loo.tested);
  else oled.print("LOO: can >=2 mau");
  oled.setCursor(0, 56); oled.printf("tin cay %d%% d=%.2f", (int)(conf * 100), nearest);
  oled.display();
}
