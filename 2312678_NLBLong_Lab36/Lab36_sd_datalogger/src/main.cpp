/*
 * LAB 36 - Ghi dữ liệu (data logger) DHT22 ra thẻ microSD dạng CSV
 * DHT22 GPIO14 | microSD SPI: CS 10, MOSI 11, SCK 12, MISO 13 | LED GPIO17 nháy khi ghi | Nút GPIO4 = in file
 * Lệnh Serial: "dump" in file, "clear" xoá file, "ls" liệt kê thư mục gốc.
 */
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <DHT.h>

#define SD_CS 10
#define SD_MOSI 11
#define SD_SCK 12
#define SD_MISO 13
#define DHT_PIN 14
#define LED_PIN 17
#define BTN_PIN 4
const char* LOG_FILE = "/log.csv";
const unsigned long LOG_MS = 5000;

DHT dht(DHT_PIN, DHT22);
bool sdOk = false;

void dumpFile() {
  File f = SD.open(LOG_FILE);
  if (!f) { Serial.println("Chua co file log"); return; }
  Serial.printf("----- %s (%u bytes) -----\n", LOG_FILE, (unsigned)f.size());
  while (f.available()) Serial.write(f.read());
  f.close();
  Serial.println("----- het -----");
}

void listRoot() {
  File root = SD.open("/");
  for (File e = root.openNextFile(); e; e = root.openNextFile()) {
    Serial.printf("  %s  %u bytes\n", e.name(), (unsigned)e.size());
    e.close();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT); pinMode(BTN_PIN, INPUT_PULLUP);
  dht.begin();
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  sdOk = SD.begin(SD_CS);
  Serial.println(sdOk ? "The SD san sang" : "Khong khoi tao duoc the SD!");
  if (sdOk && !SD.exists(LOG_FILE)) {
    File f = SD.open(LOG_FILE, FILE_WRITE);
    f.println("uptime_s,temperature_c,humidity_pct");     // dòng tiêu đề CSV
    f.close();
  }
}

void loop() {
  static unsigned long t = 0;
  if (sdOk && millis() - t >= LOG_MS) {
    t = millis();
    float h = dht.readHumidity(), c = dht.readTemperature();
    if (!isnan(h) && !isnan(c)) {
      File f = SD.open(LOG_FILE, FILE_APPEND);
      if (f) {
        digitalWrite(LED_PIN, HIGH);
        f.printf("%lu,%.1f,%.1f\n", millis() / 1000, c, h);
        f.close();
        digitalWrite(LED_PIN, LOW);
        Serial.printf("Ghi: %lu,%.1f,%.1f\n", millis() / 1000, c, h);
      }
    }
  }
  static int last = HIGH; static unsigned long tb = 0;
  int b = digitalRead(BTN_PIN);
  if (b != last && millis() - tb > 50) { tb = millis(); last = b; if (b == LOW && sdOk) dumpFile(); }

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n'); cmd.trim();
    if (!sdOk) return;
    if (cmd == "dump") dumpFile();
    else if (cmd == "ls") listRoot();
    else if (cmd == "clear") { SD.remove(LOG_FILE); File f = SD.open(LOG_FILE, FILE_WRITE); f.println("uptime_s,temperature_c,humidity_pct"); f.close(); Serial.println("Da xoa log"); }
  }
}
