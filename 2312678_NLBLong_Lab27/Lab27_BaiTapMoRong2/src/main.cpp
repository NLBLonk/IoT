
/*
 * LAB 27 - MQ-2 bao ro ri khi gas
 * Board: ESP32-S3-DevKitC-1 | Wokwi + PlatformIO
 * Phan: bai tap mo rong 2
 *
 * MQ2 AO=GPIO2, DO=GPIO15
 * LCD SDA=GPIO41, SCL=GPIO40
 * Buzzer=GPIO18, LED do=GPIO17, Relay=GPIO39
 *
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define MQ2_AOUT    2
#define MQ2_DOUT   15
#define LED_RED    17
#define BUZZER_PIN 18
#define RELAY_PIN  39
#define I2C_SDA    41
#define I2C_SCL    40

LiquidCrystal_I2C lcd(0x27, 16, 2);

enum GasLevel {SAFE = 0, WARNING = 1, DANGER = 2};
GasLevel gasLevel = SAFE;

const uint32_t CALIBRATION_MS = 3000, SAMPLE_MS = 100, DISPLAY_MS = 300, LOG_MS = 1000, BUZZER_CH = 0;

uint32_t calibrationStart = 0, lastSample = 0, lastDisplay = 0, lastLog = 0, calibrationSum = 0;
uint16_t calibrationCount = 0;

float baselineADC = 1.0f, ratio = 1.0f;

int rawADC = 0;
bool calibrated = false;

// Wi-Fi va MQTT
const char* WIFI_SSID = "Wokwi-GUEST";
const char* MQTT_HOST = "broker.hivemq.com";
const int MQTT_PORT = 1883;
const char* MQTT_TOPIC = "dlu/iot/lab27/2312678/gas/alert";

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

uint32_t lastMqttTry = 0, lastMqttReport = 0;
bool mqttNeedsReport = false;

// Ten trang thai
const char* levelName(GasLevel value) {
  switch (value) {
    case WARNING: return "CHU Y";
    case DANGER:  return "NGUY HIEM";
    default:      return "AN TOAN";
  }
}

// Hien thi LCD
void displayLine(int row, const char* value) {
  char padded[17];
  snprintf(padded, sizeof(padded), "%-16.16s", value);

  lcd.setCursor(0, row);
  lcd.print(padded);
}

// Khoi tao buzzer
void setupBuzzer() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(BUZZER_PIN, 1900, 8);
  ledcWriteTone(BUZZER_PIN, 0);
#else
  ledcSetup(BUZZER_CH, 1900, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CH);
  ledcWriteTone(BUZZER_CH, 0);
#endif
}

// Bat hoac tat buzzer
void setBuzzer(bool on) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(BUZZER_PIN, on ? 1900 : 0);
#else
  ledcWriteTone(BUZZER_CH, on ? 1900 : 0);
#endif
}

// Dieu khien relay, LED va buzzer
void updateAlarmOutputs() {
  bool fanOn =  calibrated && gasLevel >= WARNING;
  bool danger = calibrated && gasLevel == DANGER;

  digitalWrite(RELAY_PIN, fanOn ? HIGH : LOW);
  digitalWrite(LED_RED, danger && (millis() / 250) % 2);

  static bool buzzerWasOn = false;
  bool buzzerOn = danger && (millis() % 700 < 280);

  if (buzzerOn != buzzerWasOn) {
    setBuzzer(buzzerOn);
    buzzerWasOn = buzzerOn;
  }
}

// Ket noi va gui du lieu MQTT
void maintainMQTT() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (!mqttClient.connected()) {
    if (millis() - lastMqttTry < 5000) return;
    
    lastMqttTry = millis();
    String clientId = String("dlu-lab27-") + String((uint32_t)ESP.getEfuseMac(), HEX);

    if (mqttClient.connect(clientId.c_str())) {
      Serial.print("MQTT da ket noi broker cong khai.\r\n");
      mqttNeedsReport = true;
    } else {
      Serial.printf("MQTT loi: state=%d, thu lai sau 5s\r\n", mqttClient.state());
      return;
    }
  }

  mqttClient.loop();

  if (mqttNeedsReport || millis() - lastMqttReport >= 10000) {
    char payload[160];
    snprintf(payload, sizeof(payload),
      "{\"level\":\"%s\",\"adc\":%d,"
      "\"ratio\":%.2f,\"fan\":%s}", levelName(gasLevel), rawADC, ratio, gasLevel >= WARNING ? "true" : "false");

    if (mqttClient.publish(MQTT_TOPIC, payload)) {
      mqttNeedsReport = false;
      lastMqttReport = millis();
      Serial.printf("MQTT publish [%s]: %s\r\n", MQTT_TOPIC, payload);
    }
  }
}

// Doc va phan muc MQ-2
void sampleGas() {
  rawADC = analogRead(MQ2_AOUT);

  if (!calibrated) {
    calibrationSum += (uint32_t)rawADC;
    calibrationCount++;

    if (millis() - calibrationStart >= CALIBRATION_MS) {
      baselineADC = calibrationCount ? (float)calibrationSum / calibrationCount : 1.0f;

      if (baselineADC < 1.0f) baselineADC = 1.0f;

      calibrated = true;
      Serial.printf("Hieu chuan xong: ADC nen=%.1f (%u mau)\r\n", baselineADC, calibrationCount);
    }
    return;
  }

  ratio = (float)rawADC / baselineADC;
  GasLevel oldLevel = gasLevel;

  // Nguong canh bao trong Wokwi
  if (ratio >= 1.08f) gasLevel = DANGER;
  else if (ratio >= 1.03f) gasLevel = WARNING;
  else gasLevel = SAFE;

  if (gasLevel != oldLevel) {
    Serial.printf("DOI MUC: %s -> %s | ADC=%d | ratio=%.2f\r\n", levelName(oldLevel), levelName(gasLevel), rawADC, ratio);
    mqttNeedsReport = true;
  }
}

// Cap nhat LCD
void displayStatus() {
  char line[32];

  if (!calibrated) {
    displayLine(0, "MQ-2 HIEU CHUAN");
    uint32_t elapsed = millis() - calibrationStart;
    unsigned remain = elapsed >= CALIBRATION_MS ? 0 : (CALIBRATION_MS - elapsed + 999) / 1000;

    snprintf(line, sizeof(line), "Con %u giay", remain);
    displayLine(1, line);
    return;
  }

  snprintf(line, sizeof(line), "MQ2 %s", levelName(gasLevel));
  displayLine(0, line);

  snprintf(line, sizeof(line), "A:%4d x%.2f", rawADC, ratio);
  displayLine(1, line);
}

// SETUP
void setup() {
  Serial.begin(115200);

  pinMode(MQ2_DOUT, INPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  digitalWrite(LED_RED, LOW);
  digitalWrite(RELAY_PIN, LOW);

  analogReadResolution(12);
  analogSetPinAttenuation(MQ2_AOUT,ADC_11db);

  setupBuzzer();
  Wire.begin(I2C_SDA, I2C_SCL);

  lcd.init();
  lcd.backlight();

  calibrationStart = millis();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, "");

  mqttClient.setServer(MQTT_HOST,MQTT_PORT);

  Serial.print("LAB 27 - MO RONG 2 - CANH BAO MQTT\r\n");
  Serial.print("Hieu chuan trong 3 giay: giu MQ-2 o ppm nen.\r\n");

  displayStatus();
}

// LOOP
void loop() {
  uint32_t now = millis();

  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;
    sampleGas();
  }

  if (calibrated) maintainMQTT();
  
  updateAlarmOutputs();

  if (now - lastDisplay >= DISPLAY_MS) {
    lastDisplay = now;
    displayStatus();
  }

  if (calibrated && now - lastLog >= LOG_MS) {
    lastLog = now;

    Serial.printf("ADC=%d x%.2f | %s | WiFi=%s MQTT=%s\r\n",rawADC,ratio,levelName(gasLevel),
      WiFi.status() == WL_CONNECTED ? "OK" : "...", mqttClient.connected() ? "OK" : "..."); 
  }
}