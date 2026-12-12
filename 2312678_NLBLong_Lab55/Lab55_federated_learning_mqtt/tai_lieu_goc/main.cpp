/*
 * LAB 55 - FEDERATED LEARNING qua MQTT: ESP32 là một client học cục bộ, server Python tổng hợp FedAvg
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

#define SESSION "dlu-sv01"          // đổi cho mỗi nhóm; server chạy với --session cùng giá trị
#define CLIENT_ID "esp32-sv01"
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
// Vòng huấn luyện đang chờ xử lý (callback chỉ ghi lại, loop() mới huấn luyện -> callback ngắn)
volatile bool pendingRound = false; int pRound; float pW[NW], pLr; int pEpochs;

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

void localTrain(float lr, int epochs) {           // SGD, thứ tự ngẫu nhiên mỗi epoch
  int idx[MAX_N]; for (int i = 0; i < nData; i++) idx[i] = i;
  for (int e = 0; e < epochs; e++) {
    for (int i = nData - 1; i > 0; i--) { int j = random(i + 1); int tmp = idx[i]; idx[i] = idx[j]; idx[j] = tmp; }
    for (int k = 0; k < nData; k++) {
      const float* x = X[idx[k]];
      float err = predict(x) - Y[idx[k]];
      for (int j = 0; j < 3; j++) w[j] -= lr * err * x[j];
      w[3] -= lr * err;
    }
  }
}

void onMessage(char* topic, byte* payload, unsigned int len) {
  JsonDocument d;
  if (deserializeJson(d, payload, len)) return;
  int r = d["round"] | -1;
  if (r <= lastRound || !d["w"].is<JsonArray>()) return;
  for (int i = 0; i < NW; i++) pW[i] = d["w"][i] | 0.0;
  pRound = r; pLr = d["lr"] | 0.1; pEpochs = d["epochs"] | 5;
  pendingRound = true;
}

void doRound() {
  pendingRound = false;
  memcpy(w, pW, sizeof(w));                       // nhận mô hình toàn cục
  lastRound = pRound;
  if (nData < MIN_N) {
    Serial.printf("Vong %d: chua du du lieu (%d/%d), bo qua\n", pRound, nData, MIN_N);
    lcd.setCursor(0, 0); lcd.printf("R%-3d thieu du lieu", pRound); return;
  }
  float before = mse();
  digitalWrite(LED_PIN, HIGH);
  unsigned long t0 = millis();
  localTrain(pLr, pEpochs);
  digitalWrite(LED_PIN, LOW);
  float after = mse(); lastLoss = after;
  JsonDocument u;
  u["client"] = CLIENT_ID; u["round"] = pRound; u["n"] = nData;
  JsonArray a = u["w"].to<JsonArray>(); for (int i = 0; i < NW; i++) a.add(w[i]);
  u["loss_before"] = before; u["loss_after"] = after;
  char buf[256]; size_t n = serializeJson(u, buf);
  mqtt.publish((BASE + "/update").c_str(), (const uint8_t*)buf, n);
  Serial.printf("Vong %d: n=%d, MSE %.5f -> %.5f (%lu ms) | w=[%.3f %.3f %.3f %.3f]\n",
                pRound, nData, before, after, millis() - t0, w[0], w[1], w[2], w[3]);
  lcd.setCursor(0, 0); lcd.printf("R%-3d n=%-3d gui OK ", pRound, nData);
}

void ensureMqtt() {
  static unsigned long lastTry = 0;
  if (mqtt.connected() || millis() - lastTry < 3000) return;
  lastTry = millis();
  String id = String(CLIENT_ID) + "-" + String((uint32_t)esp_random(), HEX);
  if (mqtt.connect(id.c_str())) { mqtt.subscribe((BASE + "/global").c_str(), 1); Serial.println("MQTT OK, cho mo hinh toan cuc"); }
}

void setup() {
  Serial.begin(115200);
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
  if (millis() - t >= 1000) {                     // thu 1 mẫu/giây
    t = millis();
    float c = dht.readTemperature(), h = dht.readHumidity();
    if (!isnan(c) && !isnan(h)) addSample(c, h);
    if (nData && !isnan(c)) {
      float x[3]; features(c, h, x);
      lcd.setCursor(0, 1);
      lcd.printf("HI %.1f AI %.1f  ", dht.computeHeatIndex(c, h, false), predict(x) * 50);   // nhãn thật vs dự đoán
    }
  }
}
