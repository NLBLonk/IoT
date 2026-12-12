/*
 * LAB 54 - AI server qua MQTT: ESP32 gửi đặc trưng, server Python (scikit-learn IsolationForest)
 *          học "trạng thái bình thường" của máy và gửi cảnh báo bất thường ngược về thiết bị.
 * DHT22 GPIO14 | MQ-2 AOUT GPIO2 | Biến trở GPIO1 = "độ rung" | LED GPIO17 | Buzzer GPIO18 | LCD1602
 * Publish  dlu/iot/<ID>/ml/features {"seq","temp","hum","gas","vib"} mỗi 1 s
 * Subscribe dlu/iot/<ID>/ml/result  {"phase":"train"|"detect","anomaly":0|1,"score":..,"msg":".."}
 */
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>
#include <DHT.h>

#define STUDENT_ID "2312678-lab54-b2"
#define DHT_PIN 14
#define GAS_PIN 2
#define VIB_PIN 1
#define LED_PIN 17
#define BUZZER 18
const String BASE = String("dlu/iot/") + STUDENT_ID + "/ml";

WiFiClient net; PubSubClient mqtt(net);
DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);
bool anomaly = false; float score = 0; String phase = "?";
float temp = NAN, hum = NAN; unsigned long seq = 0, lastResult = 0;

void onMessage(char* topic, byte* payload, unsigned int len) {
  JsonDocument d;
  if (deserializeJson(d, payload, len)) return;
  phase = d["phase"] | "?";
  anomaly = d["anomaly"] | 0;
  score = d["score"] | 0.0;
  lastResult = millis();
  Serial.printf("[AI] phase=%s anomaly=%d score=%+.3f source=%s\n",
                phase.c_str(), (int)anomaly, score, d["source"] | "UNSPECIFIED");
  lcd.setCursor(0, 0);
  if (phase == "train") lcd.printf("AI hoc: %-3d mau  ", d["n"] | 0);
  else lcd.printf("%s s=%+.2f   ", anomaly ? "BAT THUONG" : "Binh thuong", score);
}

void ensureMqtt() {
  static unsigned long lastTry = 0;
  if (mqtt.connected() || millis() - lastTry < 3000) return;
  lastTry = millis();
  String id = String("esp32-ml-") + STUDENT_ID + "-" + String((uint32_t)esp_random(), HEX);
  if (mqtt.connect(id.c_str())) { mqtt.subscribe((BASE + "/result").c_str()); Serial.println("MQTT OK"); }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();
  Wire.begin(41, 40); lcd.init(); lcd.backlight(); lcd.print("Ket noi WiFi...");
  WiFi.begin("Wokwi-GUEST", "");
  while (WiFi.status() != WL_CONNECTED) delay(300);
  mqtt.setServer("broker.hivemq.com", 1883); mqtt.setCallback(onMessage);
  mqtt.setBufferSize(768); // 4 raw + 8 window features
  lcd.clear(); lcd.print("Cho AI server...");
}

void loop() {
  ensureMqtt(); mqtt.loop();
  bool alert = anomaly && millis() - lastResult < 5000;       // mất kết nối server -> tự tắt cảnh báo
  digitalWrite(LED_PIN, alert);
  if (alert && (millis() / 300) % 2) tone(BUZZER, 2200); else noTone(BUZZER);

  static unsigned long tDht = 0;
  if (millis() - tDht > 2000) { tDht = millis(); float c = dht.readTemperature(), h = dht.readHumidity(); if (!isnan(c) && !isnan(h)) { temp = c; hum = h; } }
  // Lấy 1 mẫu/giây; 10 mẫu gần nhất ~ cửa sổ 10 giây.
  static unsigned long t = 0;
  if (millis() - t < 1000 || isnan(temp) || isnan(hum)) return;
  t = millis();
  const float raw[4] = {temp, hum, (float)analogRead(GAS_PIN), (float)analogRead(VIB_PIN)};
  static float ring[10][4] = {};
  static uint8_t idx = 0, count = 0;
  for (int c = 0; c < 4; ++c) ring[idx][c] = raw[c];
  idx = (idx + 1) % 10;
  if (count < 10) ++count;
  // Không xuất đặc trưng cho đến khi có đủ cửa sổ.
  if (count < 10 || !mqtt.connected()) return;
  const char* meanKeys[4] = {"temp_mean", "hum_mean", "gas_mean", "vib_mean"};
  const char* stdKeys[4] = {"temp_std", "hum_std", "gas_std", "vib_std"};
  JsonDocument d;
  d["seq"] = ++seq; d["temp"] = raw[0]; d["hum"] = raw[1];
  d["gas"] = (int)raw[2]; d["vib"] = (int)raw[3];
  for (int c = 0; c < 4; ++c) {
    float mean = 0, variance = 0;
    for (int j = 0; j < 10; ++j) mean += ring[j][c];
    mean /= 10.0f;
    for (int j = 0; j < 10; ++j) {
      const float diff = ring[j][c] - mean;
      variance += diff * diff;
    }
    variance /= 10.0f; // độ lệch chuẩn tổng thể, N=10
    d[meanKeys[c]] = mean;
    d[stdKeys[c]] = sqrtf(variance);
  }
  char buf[768]; size_t n = serializeJson(d, buf, sizeof(buf));
  if (n == 0 || n >= sizeof(buf)) { Serial.println("MQTT JSON overflow"); return; }
  bool sent = mqtt.publish((BASE + "/features").c_str(), (const uint8_t*)buf, n);
  Serial.printf("[window10] seq=%lu sent=%d vibMean=%.1f vibStd=%.1f\n", seq, (int)sent,
                d["vib_mean"].as<float>(), d["vib_std"].as<float>());
  lcd.setCursor(0, 1); lcd.printf("%.0fC g%-4d v%-4d", temp, (int)raw[2], (int)raw[3]);
}
