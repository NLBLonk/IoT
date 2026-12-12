/*
 * LAB 50 - BAI TAP MO RONG 3: Gui TOAN BO dataset len MQTT sau khi SAVE
 * MPU6050 + OLED (I2C) | BTN1 GPIO4: ghi 1 mẫu cho lớp đang chọn | BTN2 GPIO5: đổi lớp
 * BTN3 GPIO6: nhấn = lưu dataset vào flash, giữ 2 s = xoá dataset | Buzzer GPIO18
 * Đặc trưng: trung bình ax, ay, az và độ lệch chuẩn |a| trong cửa sổ 25 mẫu (0.5 s).
 * Du lieu van duoc luu trong flash; MQTT gui bat dau -> tung mau -> ket thuc.
 * Moi ban tin la JSON nho, tranh vuot gioi han PubSubClient.
 * Van hoat dong khi mat mang, cho gui lai khi ket noi lai.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <stdio.h>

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

// Wokwi: WiFi ao Wokwi-GUEST. Khi dung board that, sua thong tin WiFi.
// Broker cong khai KHONG ma hoa, CHI su dung cho dataset thu nghiem.
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* MQTT_HOST = "broker.hivemq.com";
constexpr uint16_t MQTT_PORT = 1883;
constexpr unsigned long RETRY_INTERVAL_MS = 5000;
constexpr unsigned long SEND_INTERVAL_MS = 100;

WiFiClient networkClient;
PubSubClient mqtt(networkClient);
char mqttClientId[36] = {};
char mqttTopic[96] = {};
Sample uploadSnapshot[MAX_SAMPLES]; // Ban sao de REC khong lam thay doi lo gui dang truyen
int uploadCount = 0, uploadIndex = 0;
unsigned long uploadSession = 0;
enum UploadPhase { UP_IDLE, UP_BEGIN, UP_SAMPLES, UP_END };
UploadPhase phase = UP_IDLE;
unsigned long lastWiFiTry = 0, lastMQTTTry = 0, lastPublish = 0;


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
  if (!prefs.begin("knn", false)) { Serial.println("NVS: loi mo flash"); return; }
  size_t bytes = sizeof(Sample) * static_cast<size_t>(nData);
  // Khong ghi blob 0 byte: xoa blob cu khi nguoi dung giu SAVE.
  bool ok = nData == 0 ? prefs.remove("d") || prefs.getBytesLength("d") == 0
                       : prefs.putBytes("d", data, bytes) == bytes;
  if (ok) prefs.putInt("n", nData);
  prefs.end();
  if (!ok) Serial.println("NVS: luu dataset khong thanh cong");
}
void loadData() {
  if (!prefs.begin("knn", true)) return;
  int count = prefs.getInt("n", 0);
  size_t bytes = count > 0 && count <= MAX_SAMPLES ? sizeof(Sample) * static_cast<size_t>(count) : 0;
  if (count >= 0 && count <= MAX_SAMPLES && prefs.getBytesLength("d") == bytes) {
    if (count == 0 || prefs.getBytes("d", data, bytes) == bytes) nData = count;
    for (int i = 0; i < nData; i++) if (data[i].label >= N_CLASS) { nData = 0; break; }
  } else Serial.println("NVS: bo qua dataset khong hop le");
  prefs.end();
}

// Nhan SAVE: dong bang dataset tai thoi diem nay de gui thanh 1 batch nhat quan.
void queueUpload() {
  uploadCount = nData;
  if (uploadCount) memcpy(uploadSnapshot, data, sizeof(Sample) * uploadCount);
  uploadIndex = 0;
  uploadSession = millis();
  phase = UP_BEGIN;
  Serial.printf("[MQTT] Xep hang gui %d mau; session=%lu\n", uploadCount, uploadSession);
  Serial.printf("[MQTT] Topic: %s\n", mqttTopic);
}

// Non-blocking theo tung ban tin, khong cho mang trong setup/loop.
// PubSubClient publish() la QoS 0: thanh cong nghia la da ghi vao TCP,
// KHONG phai da duoc server xac nhan xu ly xong.
void serviceMQTT() {
  unsigned long now = millis();
  if (WiFi.status() != WL_CONNECTED) {
    if (mqtt.connected()) mqtt.disconnect();
    if (now - lastWiFiTry >= RETRY_INTERVAL_MS) {
      lastWiFiTry = now;
      Serial.println("[WiFi] Dang ket noi lai...");
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    return;
  }
  if (!mqtt.connected()) {
    if (now - lastMQTTTry < RETRY_INTERVAL_MS) return;
    lastMQTTTry = now;
    if (mqtt.connect(mqttClientId)) {
      Serial.println("[MQTT] Da ket noi broker");
      // Neu dot ket noi khi gui do, phat lai TOAN BO batch cung session.
      if (phase != UP_IDLE) { phase = UP_BEGIN; uploadIndex = 0; }
    } else {
      Serial.printf("[MQTT] Khong ket noi duoc (state=%d)\n", mqtt.state());
      return;
    }
  }
  mqtt.loop();
  if (phase == UP_IDLE || now - lastPublish < SEND_INTERVAL_MS) return;
  lastPublish = now;

  char payload[256];
  if (phase == UP_BEGIN) {
    snprintf(payload, sizeof(payload),
      "{\"event\":\"begin\",\"session\":%lu,\"count\":%d,\"feature_names\":[\"ax_g\",\"ay_g\",\"az_g\",\"std_a_g\"]}",
      uploadSession, uploadCount);
  } else if (phase == UP_SAMPLES && uploadIndex < uploadCount) {
    const Sample& sample = uploadSnapshot[uploadIndex];
    snprintf(payload, sizeof(payload),
      "{\"event\":\"sample\",\"session\":%lu,\"index\":%d,\"label\":%u,\"features\":[%.5f,%.5f,%.5f,%.5f]}",
      uploadSession, uploadIndex, static_cast<unsigned>(sample.label),
      sample.f[0], sample.f[1], sample.f[2], sample.f[3]);
  } else {
    phase = UP_END;
    snprintf(payload, sizeof(payload),
      "{\"event\":\"end\",\"session\":%lu,\"count\":%d}",
      uploadSession, uploadCount);
  }

  if (!mqtt.publish(mqttTopic, payload, false)) {
    Serial.println("[MQTT] Publish that bai, se gui lai tu dau sau khi ket noi lai");
    mqtt.disconnect();
    phase = UP_BEGIN;
    uploadIndex = 0;
    return;
  }
  if (phase == UP_BEGIN) {
    phase = UP_SAMPLES;
  } else if (phase == UP_SAMPLES) {
    ++uploadIndex;
    if (uploadIndex >= uploadCount) phase = UP_END;
  } else if (phase == UP_END) {
    phase = UP_IDLE;
    Serial.printf("[MQTT] Da publish batch %lu (%d mau) - QoS0, chua co ACK ung dung\n",
                  uploadSession, uploadCount);
  }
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
  // Client ID va topic tach rieng cho tung board; subscriber dung wildcard '+'.
  snprintf(mqttClientId, sizeof(mqttClientId), "lab50-%08lX",
           static_cast<unsigned long>(ESP.getEfuseMac()));
  snprintf(mqttTopic, sizeof(mqttTopic), "dlu/lab50/2312678/%s/dataset", mqttClientId);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(384);
  mqtt.setSocketTimeout(2);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWiFiTry = millis();
  Serial.printf("[MQTT] Broker %s:%d; topic %s\n", MQTT_HOST, MQTT_PORT, mqttTopic);
}

void loop() {
  serviceMQTT();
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
  if (p3 && digitalRead(BTN[2]) == LOW && millis() - p3 > 2000) { nData = 0; saveData(); phase = UP_IDLE; p3 = 0; tone(BUZZER, 400, 400); Serial.println("Da xoa dataset"); }
  if (p3 && digitalRead(BTN[2]) == HIGH) { saveData(); queueUpload(); p3 = 0; tone(BUZZER, 2000, 100); Serial.printf("Da luu %d mau\n", nData); }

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
  oled.setCursor(0, 46); oled.printf("c=%d%% d=%.2f", (int)(conf * 100), nearest);
  oled.setCursor(0, 56);
  if (phase != UP_IDLE) oled.printf("MQTT gui %d/%d", uploadIndex, uploadCount);
  else oled.printf("MQTT: %s", mqtt.connected() ? "ONLINE" : "OFFLINE");
  oled.display();
}
