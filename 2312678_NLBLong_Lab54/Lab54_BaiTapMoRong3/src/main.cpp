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

#define STUDENT_ID "2312678-lab54-b3"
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
String geminiText = ""; unsigned long geminiUntil = 0;
float temp = NAN, hum = NAN; unsigned long seq = 0, lastResult = 0;

void onMessage(char* topic, byte* payload, unsigned int len) {
  JsonDocument d;
  if (deserializeJson(d, payload, len)) return;
  if (String(topic) == BASE + "/explanation") {
    const char* message = d["explanation"] | "";
    geminiText = String(message);
    geminiUntil = millis() + 15000; // cuộn dòng LCD trong 15 giây
    Serial.printf("[Gemini] %s\n", geminiText.c_str());
    return;
  }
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
  if (mqtt.connect(id.c_str())) {
    mqtt.subscribe((BASE + "/result").c_str());
    mqtt.subscribe((BASE + "/explanation").c_str());
    Serial.println("MQTT OK");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();
  Wire.begin(41, 40); lcd.init(); lcd.backlight(); lcd.print("Ket noi WiFi...");
  WiFi.begin("Wokwi-GUEST", "");
  while (WiFi.status() != WL_CONNECTED) delay(300);
  mqtt.setServer("broker.hivemq.com", 1883); mqtt.setCallback(onMessage);
  mqtt.setBufferSize(512); // JSON giải thích dài hơn bản tin cảm biến
  lcd.clear(); lcd.print("Cho AI server...");
}

void loop() {
  ensureMqtt(); mqtt.loop();
  bool alert = anomaly && millis() - lastResult < 5000;       // mất kết nối server -> tự tắt cảnh báo
  digitalWrite(LED_PIN, alert);
  if (alert && (millis() / 300) % 2) tone(BUZZER, 2200); else noTone(BUZZER);

  static unsigned long tDht = 0;
  if (millis() - tDht > 2000) { tDht = millis(); float c = dht.readTemperature(), h = dht.readHumidity(); if (!isnan(c) && !isnan(h)) { temp = c; hum = h; } }
  static unsigned long t = 0;
  if (millis() - t < 1000 || !mqtt.connected() || isnan(temp)) return;
  t = millis();
  JsonDocument d;
  d["seq"] = ++seq; d["temp"] = temp; d["hum"] = hum;
  d["gas"] = analogRead(GAS_PIN); d["vib"] = analogRead(VIB_PIN);
  char buf[160]; size_t n = serializeJson(d, buf);
  mqtt.publish((BASE + "/features").c_str(), (const uint8_t*)buf, n);
  lcd.setCursor(0, 1);
  if (geminiText.length() > 0 && (long)(geminiUntil - millis()) > 0) {
    // Cuộn một đoạn giải thích 16 ký tự; không thay đổi logic còi/LED.
    String padded = geminiText + "                ";
    const size_t offset = (millis() / 500) % padded.length();
    String twice = padded + padded;
    lcd.print(twice.substring(offset, offset + 16));
  } else {
    lcd.printf("%.0fC g%-4d v%-4d", temp, d["gas"].as<int>(), d["vib"].as<int>());
  }
}
