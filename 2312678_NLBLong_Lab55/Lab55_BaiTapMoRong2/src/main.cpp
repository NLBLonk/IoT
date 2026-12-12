/*
 * LAB 55 - FEDERATED LEARNING qua MQTT: ESP32 là một client học cục bộ, server Python tổng hợp FedAvg
 * BTMR2: bo sung FedProx voi mu do server gui; mu=0 thi tuong duong FedAvg.
 * Bài toán: hồi quy dự đoán chỉ số nóng bức (Heat Index) từ nhiệt độ & độ ẩm DHT22.
 *   Nhãn cục bộ y = dht.computeHeatIndex(T, H)  -> dữ liệu không bao giờ rời thiết bị, chỉ gửi TRỌNG SỐ.
 *   Mô hình: y/50 = w0*x0 + w1*x1 + w2*x0*x1 + b,  x0 = T/50, x1 = H/100
 * Topic: dlu/fl/<SESSION>/global (server -> client, retained) {"round","w":[w0,w1,w2,b],"lr","epochs"}
 *        dlu/fl/<SESSION>/update (client -> server)           {"client","round","n","w","loss_before","loss_after"}
 * DHT22 GPIO14 | LCD1602 | LED GPIO17 nháy khi huấn luyện | Nút GPIO4: xoá dữ liệu cục bộ
 * Kéo thanh trượt DHT22 trong lúc chạy để ESP32 thu được dữ liệu đa dạng hơn.
 */
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <math.h>
#include <string.h>

#define SESSION "dlu-2312678-lab55-btmr2"          // đổi cho mỗi nhóm; server chạy với --session cùng giá trị
#define CLIENT_ID "esp32-2312678-btmr2"
#define DHT_PIN 14
#define LED_PIN 17
#define BTN_PIN 4
const String BASE = String("dlu/fl/") + SESSION;
const int NW = 4, MAX_N = 200, MIN_N = 10;

WiFiClient net; PubSubClient mqtt(net);
DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);

float X[MAX_N][3], Y[MAX_N]; int nData = 0, head = 0;
float w[NW] = {0, 0, 0, 0};
int lastRound = -1; float lastLoss = NAN;
String activeRunId = "";  // khoi tao lai round khi server chay phien moi
// Vòng huấn luyện đang chờ xử lý (callback chỉ ghi lại, loop() mới huấn luyện -> callback ngắn)
volatile bool pendingRound = false; int pRound; float pW[NW], pLr, pMu; int pEpochs;

void features(float t, float h, float* x) { x[0] = t / 50; x[1] = h / 100; x[2] = x[0] * x[1]; }
float predict(const float* x) { return w[0] * x[0] + w[1] * x[1] + w[2] * x[2] + w[3]; }
float mse() {
  if (!nData) return NAN;
  float s = 0; for (int i = 0; i < nData; i++) { float e = predict(X[i]) - Y[i]; s += e * e; }
  return s / nData;
}

void addSample(float t, float h) {
  float hi = dht.computeHeatIndex(t, h, false);
  features(t, h, X[head]); Y[head] = hi / 50;
  head = (head + 1) % MAX_N; if (nData < MAX_N) nData++;
}

void localTrain(float lr, int epochs, float mu, const float* globalW) {           // SGD, thứ tự ngẫu nhiên mỗi epoch
  int idx[MAX_N]; for (int i = 0; i < nData; i++) idx[i] = i;
  for (int e = 0; e < epochs; e++) {
    for (int i = nData - 1; i > 0; i--) { int j = random(i + 1); int tmp = idx[i]; idx[i] = idx[j]; idx[j] = tmp; }
    for (int k = 0; k < nData; k++) {
      const float* x = X[idx[k]];
      float err = predict(x) - Y[idx[k]];
      // FedProx: gradient MSE/2 + (mu/2)*||w-w_global||^2.
      for (int j = 0; j < 3; j++) w[j] -= lr * (err * x[j] + mu * (w[j] - globalW[j]));
      w[3] -= lr * (err + mu * (w[3] - globalW[3]));
    }
  }
}

void onMessage(char* topic, byte* payload, unsigned int len) {
  JsonDocument d;
  if (deserializeJson(d, payload, len)) return;
  String topicStr(topic);
  if (topicStr == BASE + "/ack") {
    const char* who = d["client"] | "";
    const char* rid = d["run_id"] | "";
    int ackRound = d["round"] | -1;
    if (strcmp(who, CLIENT_ID) == 0 && activeRunId == rid && ackRound == lastRound && (d["accepted"] | false)) {
      Serial.printf("[SERVER ACK] ESP update duoc nhan: round=%d, client=%s\n", ackRound, who);
      lcd.setCursor(0, 0); lcd.printf("R%-3d SERVER ACK  ", ackRound);
    }
    return;
  }
  if (topicStr != BASE + "/global") return;
  int r = d["round"] | -1;
  const char* rid = d["run_id"] | "";
  if (r < 0 || !rid[0] || !d["w"].is<JsonArray>() || d["w"].as<JsonArray>().size() != NW) return;
  float incoming[NW];
  for (int i = 0; i < NW; i++) {
    JsonVariant v = d["w"][i];
    if (!(v.is<float>() || v.is<double>() || v.is<int>())) return;
    incoming[i] = v.as<float>();
    if (!isfinite(incoming[i]) || fabsf(incoming[i]) > 1000.0f) return;
  }
  float newLr = d["lr"] | 0.1f;
  int newEpochs = d["epochs"] | 5;
  if (!isfinite(newLr) || newLr <= 0 || newLr > 1 || newEpochs < 1 || newEpochs > 100) return;
  if (activeRunId != rid) { activeRunId = rid; lastRound = -1; }
  if (r <= lastRound) return;
  memcpy(pW, incoming, sizeof(pW));
  pRound = r; pLr = newLr; pEpochs = newEpochs;
  pMu = d["mu"] | 0.01f;
  if (!isfinite(pMu) || pMu < 0 || pMu > 10) return;
  pendingRound = true;
}

void doRound() {
  pendingRound = false;
  memcpy(w, pW, sizeof(w));                       // nhận mô hình toàn cục
  if (nData < MIN_N) {
    Serial.printf("Vong %d: chua du du lieu (%d/%d), bo qua\n", pRound, nData, MIN_N);
    lcd.setCursor(0, 0); lcd.printf("R%-3d thieu du lieu", pRound); return;
  }
  lastRound = pRound;
  float before = mse();
  digitalWrite(LED_PIN, HIGH);
  unsigned long t0 = millis();
  localTrain(pLr, pEpochs, pMu, pW);
  digitalWrite(LED_PIN, LOW);
  float after = mse(); lastLoss = after;
  JsonDocument u;
  u["client"] = CLIENT_ID; u["round"] = pRound; u["n"] = nData; u["run_id"] = activeRunId;
  JsonArray a = u["w"].to<JsonArray>(); for (int i = 0; i < NW; i++) a.add(w[i]);
  u["loss_before"] = before; u["loss_after"] = after;
  char buf[512]; size_t n = serializeJson(u, buf, sizeof(buf));
  bool queued = mqtt.publish((BASE + "/update").c_str(), (const uint8_t*)buf, n);
  if (!queued) Serial.println("MQTT: khong the xep hang update, kiem tra ket noi");
  Serial.printf("FedProx vong %d: n=%d, MSE %.5f -> %.5f (%lu ms) | w=[%.3f %.3f %.3f %.3f]\n",
                pRound, nData, before, after, millis() - t0, w[0], w[1], w[2], w[3]);
  lcd.setCursor(0, 0); lcd.printf("R%-3d n=%-3d %s", pRound, nData, queued ? "pub" : "LOI");
}

void ensureMqtt() {
  static unsigned long lastTry = 0;
  if (mqtt.connected() || millis() - lastTry < 3000) return;
  lastTry = millis();
  String id = String(CLIENT_ID) + "-" + String((uint32_t)esp_random(), HEX);
  if (mqtt.connect(id.c_str())) { mqtt.subscribe((BASE + "/global").c_str(), 1); mqtt.subscribe((BASE + "/ack").c_str(), 1); Serial.println("MQTT OK, cho mo hinh toan cuc"); }
}

void setup() {
  Serial.begin(115200);
  Serial.printf("[FL ESP CONFIG] session=%s features=%d client=%s\n", SESSION, NW - 1, CLIENT_ID);
  pinMode(LED_PIN, OUTPUT); pinMode(BTN_PIN, INPUT_PULLUP);
  dht.begin(); randomSeed(esp_random());
  Wire.begin(41, 40); lcd.init(); lcd.backlight(); lcd.print("Ket noi WiFi...");
  WiFi.begin("Wokwi-GUEST", "");
  while (WiFi.status() != WL_CONNECTED) delay(300);
  mqtt.setServer("broker.hivemq.com", 1883); mqtt.setCallback(onMessage); mqtt.setBufferSize(512);
  lcd.clear(); lcd.print("FL client san sang");
}

void loop() {
  ensureMqtt(); mqtt.loop();
  if (pendingRound) doRound();
  if (digitalRead(BTN_PIN) == LOW) { nData = 0; head = 0; Serial.println("Xoa du lieu cuc bo"); delay(300); }

  static unsigned long t = 0;
  if (millis() - t >= 2200) {                    // DHT22: >=2s moi lan do
    t = millis();
    float c = dht.readTemperature(), h = dht.readHumidity();
    if (!isnan(c) && !isnan(h)) addSample(c, h);
    if (nData && !isnan(c) && !isnan(h)) {
      float x[3]; features(c, h, x);
      lcd.setCursor(0, 1);
      lcd.printf("HI %.1f AI %.1f  ", dht.computeHeatIndex(c, h, false), predict(x) * 50);   // nhãn thật vs dự đoán
    }
  }
  static unsigned long lastReady = 0;
  if (mqtt.connected() && nData >= MIN_N && millis() - lastReady >= 5000) {
    lastReady = millis();
    JsonDocument ready;
    ready["client"] = CLIENT_ID;
    ready["n"] = nData;
    ready["features"] = NW - 1;
    String s; serializeJson(ready, s);
    mqtt.publish((BASE + "/ready").c_str(), s.c_str());
    static bool didPrint = false;
    if (!didPrint) { Serial.printf("[ESP READY] %d mau, doi server FL\n", nData); didPrint = true; }
  }
  if (nData < MIN_N && millis() % 4000 < 100) {
    lcd.setCursor(0, 0); lcd.printf("Mau DHT %d/%d    ", nData, MIN_N);
  }

}
