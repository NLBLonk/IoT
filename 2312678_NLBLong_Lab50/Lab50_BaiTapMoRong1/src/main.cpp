/*
 * LAB50 - BAI TAP MO RONG 1: k-NN nhan dang tu the va cu chi dong.
 * Them 6 dac trung gyro vao 4 dac trung gia toc cua Lab goc:
 *  - gia tri trung binh gyro 3 truc (co dau),
 *  - trung binh tri tuyet doi gyro 3 truc (nhan biet lac qua lai).
 * Gyro (rad/s) chia 2.0 de duoc ti le hop ly voi gia toc (g).
 * Lop "Lac" va "Xoay" can thu mau khi MPU dang CHUYEN DONG.
 * GPIO4: REC; GPIO5: CLASS; GPIO6: SAVE / giu 2s de xoa.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include <math.h>
#include <string.h>

constexpr int BTN[3] = {4, 5, 6};
constexpr int BUZZER = 18;
constexpr int N_CLASS = 6;
constexpr int MAX_SAMPLES = 60;
constexpr int N_FEAT = 10;
constexpr int K = 3;
constexpr int WIN = 25;                    // 25 mau x 20 ms ~= 0,5 s
constexpr float G = 9.80665f;
constexpr float GYRO_SCALE = 2.0f;         // 2 rad/s ~= 115 do/s
constexpr float UNKNOWN_DISTANCE = 0.75f; // Nguong tren dac trung da chuan hoa
const char* const CLASS_NAME[N_CLASS] = {
  "Nam phang", "Nghieng trai", "Nghieng phai", "Dung dung", "Lac", "Xoay"
};

Adafruit_MPU6050 mpu;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Preferences prefs;

struct Sample { float f[N_FEAT]; uint8_t label; };
Sample dataset[MAX_SAMPLES];
int nData = 0, curClass = 0;
float feat[N_FEAT] = {};
bool featReady = false;

// Lay thong ke trong cua so TRUOT, khong chi lay 1 gia tri gyro tai thoi diem REC.
void updateFeatures() {
  static float ax[WIN], ay[WIN], az[WIN];
  static float gx[WIN], gy[WIN], gz[WIN];
  static int index = 0, collected = 0;
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);
  ax[index] = a.acceleration.x;
  ay[index] = a.acceleration.y;
  az[index] = a.acceleration.z;
  gx[index] = g.gyro.x;
  gy[index] = g.gyro.y;
  gz[index] = g.gyro.z;
  index = (index + 1) % WIN;
  if (collected < WIN) ++collected;
  if (collected < WIN) return;

  float sax = 0, say = 0, saz = 0, sumMagnitude = 0, sumMagnitude2 = 0;
  float sgx = 0, sgy = 0, sgz = 0, absGx = 0, absGy = 0, absGz = 0;
  for (int i = 0; i < WIN; ++i) {
    sax += ax[i]; say += ay[i]; saz += az[i];
    float mag = sqrtf(ax[i] * ax[i] + ay[i] * ay[i] + az[i] * az[i]);
    sumMagnitude += mag; sumMagnitude2 += mag * mag;
    sgx += gx[i]; sgy += gy[i]; sgz += gz[i];
    absGx += fabsf(gx[i]); absGy += fabsf(gy[i]); absGz += fabsf(gz[i]);
  }
  feat[0] = sax / (WIN * G);
  feat[1] = say / (WIN * G);
  feat[2] = saz / (WIN * G);
  float avgMag = sumMagnitude / WIN;
  feat[3] = sqrtf(fmaxf(0.0f, sumMagnitude2 / WIN - avgMag * avgMag)) / G;
  feat[4] = sgx / (WIN * GYRO_SCALE);
  feat[5] = sgy / (WIN * GYRO_SCALE);
  feat[6] = sgz / (WIN * GYRO_SCALE);
  feat[7] = absGx / (WIN * GYRO_SCALE);
  feat[8] = absGy / (WIN * GYRO_SCALE);
  feat[9] = absGz / (WIN * GYRO_SCALE);
  featReady = true;
}

float distanceSquared(const float* x, const float* y) {
  float result = 0;
  for (int i = 0; i < N_FEAT; ++i) {
    float difference = x[i] - y[i];
    result += difference * difference;
  }
  return result;
}

int knn(const float* x, float& confidence, float& nearest) {
  confidence = 0;
  nearest = 1e9f;
  if (!nData) return -1;
  int indexes[K] = {-1, -1, -1};
  float distances[K] = {1e9f, 1e9f, 1e9f};
  for (int s = 0; s < nData; ++s) {
    float d = distanceSquared(x, dataset[s].f);
    for (int k = 0; k < K; ++k) {
      if (d < distances[k]) {
        for (int j = K - 1; j > k; --j) {
          distances[j] = distances[j - 1];
          indexes[j] = indexes[j - 1];
        }
        distances[k] = d;
        indexes[k] = s;
        break;
      }
    }
  }
  int votes[N_CLASS] = {};
  int used = 0;
  for (int i = 0; i < K; ++i) {
    if (indexes[i] >= 0) { ++votes[dataset[indexes[i]].label]; ++used; }
  }
  int best = 0;
  for (int c = 1; c < N_CLASS; ++c) if (votes[c] > votes[best]) best = c;
  confidence = static_cast<float>(votes[best]) / used;
  nearest = sqrtf(distances[0]);
  return best;
}

// "knngyro" khac "knn" cua Lab goc vi kich thuoc Sample da thay doi.
void saveData() {
  if (!prefs.begin("knngyro", false)) { Serial.println("Khong mo duoc NVS"); return; }
  size_t bytes = static_cast<size_t>(nData) * sizeof(Sample);
  // Khi xoa, xoa blob cu khoi NVS thay vi ghi blob 0 byte.
  bool ok = nData == 0 ? prefs.remove("samples") || prefs.getBytesLength("samples") == 0
                       : prefs.putBytes("samples", dataset, bytes) == bytes;
  if (ok) ok = prefs.putUInt("count", nData) == sizeof(uint32_t);
  prefs.end();
  Serial.println(ok ? "Luu dataset gyro vao flash: OK" : "Luu dataset gyro: LOI");
}

void loadData() {
  if (!prefs.begin("knngyro", true)) { Serial.println("Khong mo duoc NVS"); return; }
  unsigned count = prefs.getUInt("count", 0);
  if (count <= MAX_SAMPLES && prefs.getBytesLength("samples") == count * sizeof(Sample)) {
    if (count == 0 || prefs.getBytes("samples", dataset, count * sizeof(Sample)) == count * sizeof(Sample)) {
      nData = static_cast<int>(count);
      for (int s = 0; s < nData; ++s) {
        if (dataset[s].label >= N_CLASS) { nData = 0; break; }
      }
    }
  } else {
    Serial.println("Dataset flash khong dung dinh dang gyro, bo qua");
  }
  prefs.end();
}

bool edge(int button) {
  static int previous[3] = {HIGH, HIGH, HIGH};
  static unsigned long changedAt[3] = {};
  int level = digitalRead(BTN[button]);
  if (level != previous[button] && millis() - changedAt[button] >= 40) {
    previous[button] = level;
    changedAt[button] = millis();
    return level == LOW;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; ++i) pinMode(BTN[i], INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  Wire.begin(41, 40);
  if (!mpu.begin(0x68, &Wire)) { Serial.println("MPU6050 khong ket noi"); while (true) delay(1000); }
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED khong ket noi"); while (true) delay(1000);
  }
  oled.setTextColor(SSD1306_WHITE);
  loadData();
  Serial.printf("Da nap %d mau; 6 lop gom Lac va Xoay.\n", nData);
  Serial.println("CLASS: chon lop | REC: ghi mau | SAVE: luu | GIU SAVE 2s: xoa");
}

void loop() {
  static unsigned long lastSensor = 0;
  if (millis() - lastSensor >= 20) {
    lastSensor = millis();
    updateFeatures();
  }
  if (edge(1)) { curClass = (curClass + 1) % N_CLASS; tone(BUZZER, 900, 40); }
  if (edge(0) && featReady) {
    if (nData < MAX_SAMPLES) {
      memcpy(dataset[nData].f, feat, sizeof(feat));
      dataset[nData].label = static_cast<uint8_t>(curClass);
      ++nData;
      tone(BUZZER, 1600, 60);
      Serial.printf("Mau %d [%s] a=%.2f %.2f %.2f std=%.3f gyro=%.2f %.2f %.2f abs=%.2f %.2f %.2f\n",
        nData, CLASS_NAME[curClass], feat[0], feat[1], feat[2], feat[3],
        feat[4], feat[5], feat[6], feat[7], feat[8], feat[9]);
    } else { tone(BUZZER, 300, 300); Serial.println("Dataset da day (60 mau)"); }
  }

  static unsigned long pressedSave = 0;
  if (edge(2)) pressedSave = millis();
  if (pressedSave && digitalRead(BTN[2]) == LOW && millis() - pressedSave >= 2000) {
    nData = 0;
    saveData();
    pressedSave = 0;
    tone(BUZZER, 400, 400);
  }
  if (pressedSave && digitalRead(BTN[2]) == HIGH) {
    saveData();
    pressedSave = 0;
    tone(BUZZER, 2000, 100);
  }

  static unsigned long lastDisplay = 0;
  if (!featReady || millis() - lastDisplay < 150) return;
  lastDisplay = millis();
  float confidence = 0, nearest = 1e9f;
  int result = knn(feat, confidence, nearest);
  bool unknown = result < 0 || nearest > UNKNOWN_DISTANCE;

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0); oled.printf("Ghi: %s", CLASS_NAME[curClass]);
  oled.setCursor(0, 10); oled.printf("Mau: %d/%d", nData, MAX_SAMPLES);
  oled.drawFastHLine(0, 20, 128, SSD1306_WHITE);
  oled.setCursor(0, 24); oled.print("Du doan (k-NN, k=3):");
  oled.setCursor(0, 36);
  if (unknown) oled.print(nData ? "?? Khong ro" : "Chua co du lieu");
  else {
    oled.setTextSize(strlen(CLASS_NAME[result]) <= 10 ? 2 : 1);
    oled.print(CLASS_NAME[result]);
  }
  oled.setTextSize(1);
  oled.setCursor(0, 56); oled.printf("c=%d%% d=%.2f", static_cast<int>(confidence * 100), nearest);
  oled.display();
}
