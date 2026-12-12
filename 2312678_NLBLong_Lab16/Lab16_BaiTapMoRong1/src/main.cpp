/*
 * LAB 16 - BAI TAP MO RONG 1: DHT22 + MA TRAN LED MAX7219
 * ESP32-S3: DIN=11, CS=10, CLK=12, FX=4 (INPUT_PULLUP)
 * DHT22: SDA=14, VCC=3V3, GND=GND.
 * Tu dong doc DHT22 2.5 giay/lan va chay chu nhiet do tren 4 module.
 * Nut FX doi hieu ung. Serial: AUTO de tro ve DHT22; go chu khac de chay chu tuy chon.
 * Su dung millis() cho qua trinh doc sensor va debounce.
 */
#include <Arduino.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <DHTesp.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define DATA_PIN 11
#define CLK_PIN 12
#define CS_PIN 10
#define BTN_PIN 4
#define DHT_PIN 15

MD_Parola P(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
DHTesp dht;
char message[100] = "Dang doc DHT22...";
const textEffect_t EFFECTS[] = {PA_SCROLL_LEFT, PA_SCROLL_UP, PA_WIPE, PA_FADE};
const char* EFFECT_NAME[] = {"SCROLL_LEFT", "SCROLL_UP", "WIPE", "FADE"};
uint8_t effect = 0;
bool sensorMode = true;

// Message phai co bo dem ton tai trong suot thoi gian Parola chay.
void restartDisplay() {
  textEffect_t e = EFFECTS[effect];
  P.displayText(message, PA_CENTER, 60, 800, e, e);
}


void readSensor() {
  TempAndHumidity reading = dht.getTempAndHumidity();
  char newMessage[100];

  if (isnan(reading.temperature)) {
    Serial.printf("DHT22 loi: %s\r\n", dht.getStatusString());
    snprintf(newMessage, sizeof(newMessage), "LOI DHT22");
  } else {
    Serial.printf("Nhiet do DHT22: %.1f C\r\n", reading.temperature);
    snprintf(newMessage, sizeof(newMessage),
             "Nhiet do: %.1f C", reading.temperature);
  }

  // Chi khoi dong lai chu chay khi noi dung thay doi
  if (sensorMode && strcmp(message, newMessage) != 0) {
    snprintf(message, sizeof(message), "%s", newMessage);
    P.displayClear();
    restartDisplay();
  }
}

// Doc Serial theo tung ky tu, khong dung readStringUntil() gay cho.
void processSerialLine(const char* line) {
  if (strcmp(line, "AUTO") == 0 || strcmp(line, "auto") == 0) {
    sensorMode = true;
    Serial.print("Quay lai hien thi DHT22\r\n");
    readSensor();
  } else if (*line) {
    sensorMode = false;
    snprintf(message, sizeof(message), "%s", line);
    P.displayClear(); restartDisplay();
    Serial.printf("Chu tuy chon: %s\r\n", message);
  }
}

void readSerial() {
  static char line[100]; static uint8_t n = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (n) { line[n] = '\0'; processSerialLine(line); n = 0; }
    } else if (n < sizeof(line) - 1) line[n++] = c;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  dht.setup(DHT_PIN, DHTesp::DHT22);
  P.begin(); P.setIntensity(4);
  restartDisplay();
  Serial.print("LAB 16 - MR1: DHT22, nhan FX, Serial AUTO/chu\r\n");
}

void loop() {
  if (P.displayAnimate()) P.displayReset();

  static int lastBtn = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != lastBtn && millis() - tb >= 50) {
    tb = millis(); lastBtn = b;
    if (b == LOW) {
      effect = (effect + 1) % (sizeof(EFFECTS) / sizeof(EFFECTS[0]));
      restartDisplay();
      Serial.printf("Hieu ung: %s\r\n", EFFECT_NAME[effect]);
    }
  }

  static unsigned long lastSample = 0;
  if (millis() - lastSample >= 2500) {
    lastSample = millis();
    readSensor();
  }
  readSerial();
}
