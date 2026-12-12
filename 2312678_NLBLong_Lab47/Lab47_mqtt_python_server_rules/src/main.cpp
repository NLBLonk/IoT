/*
 * LAB 47 - MQTT + server Python: ghi dữ liệu (SQLite), luật tự động, gửi lệnh ngược về ESP32
 * ESP32 publish  dlu/iot/<ID>/sensors  {"temp","hum","gas","seq"} mỗi 3 s
 * ESP32 subscribe dlu/iot/<ID>/cmd     {"buzzer":0|1,"led":0|1,"msg":"..."}
 * Phía máy tính chạy python/server_rules.py (xem README).
 * DHT22 GPIO14 | MQ-2 AOUT GPIO2 | LED GPIO17 | Buzzer GPIO18 | LCD1602
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>
#include <DHT.h>

#define STUDENT_ID "2312678"
#define DHT_PIN 14
#define GAS_PIN 2
#define LED_PIN 17
#define BUZZER 18
const String BASE = String("dlu/iot/") + STUDENT_ID;

WiFiClient net;
PubSubClient mqtt(net);
DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);
bool buzzerOn = false; unsigned long seq = 0;

void onMessage(char* topic, byte* payload, unsigned int len) {
  JsonDocument d;
  if (deserializeJson(d, payload, len)) return;
  if (!d["buzzer"].isNull()) buzzerOn = d["buzzer"].as<int>();
  if (!d["led"].isNull()) digitalWrite(LED_PIN, d["led"].as<int>());
  if (d["msg"].is<const char*>()) { lcd.setCursor(0, 0); lcd.printf("%-16.16s", d["msg"].as<const char*>()); }
  Serial.printf("CMD: %.*s\r\n", (int)len, (char*)payload);
}

void ensureMqtt() {
  static unsigned long lastTry = 0;
  if (mqtt.connected() || millis() - lastTry < 3000) return;
  lastTry = millis();
  String id = String("esp32s3-l47-") + STUDENT_ID + "-" + String((uint32_t)esp_random(), HEX);
  if (mqtt.connect(id.c_str(), nullptr, nullptr, (BASE + "/status").c_str(), 1, true, "offline")) {
    mqtt.publish((BASE + "/status").c_str(), "online", true);
    mqtt.subscribe((BASE + "/cmd").c_str());
    Serial.println("MQTT OK");
  }
}

void updateBuzzer() {
  static bool soundOn = false;
  bool nextState = buzzerOn && (millis() / 250) % 2;
  if (nextState == soundOn) return;
  if (nextState) tone(BUZZER, 2000);
  else noTone(BUZZER);
  soundOn = nextState;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  dht.begin();
  Wire.begin(41, 40); lcd.init(); lcd.backlight(); lcd.print("Ket noi WiFi...");
  WiFi.begin("Wokwi-GUEST", "");
  while (WiFi.status() != WL_CONNECTED) delay(300);
  mqtt.setServer("broker.hivemq.com", 1883);
  mqtt.setCallback(onMessage);
  lcd.clear(); lcd.print("Cho server...");
}

void loop() {
  ensureMqtt();
  mqtt.loop();
  updateBuzzer();

  static unsigned long t = 0;
  if (millis() - t < 3000 || !mqtt.connected()) return;
  t = millis();
  float c = dht.readTemperature(), h = dht.readHumidity();
  JsonDocument d;
  d["seq"] = ++seq;
  if (!isnan(c)) { d["temp"] = round(c * 10) / 10.0; d["hum"] = round(h); }
  d["gas"] = analogRead(GAS_PIN);
  char buf[160]; size_t n = serializeJson(d, buf);
  mqtt.publish((BASE + "/sensors").c_str(), (const uint8_t*)buf, n);
  lcd.setCursor(0, 1); lcd.printf("%.1fC g%-4d %s  ", c, d["gas"].as<int>(), buzzerOn ? "BZ" : "  ");
}