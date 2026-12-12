/*
 * LAB 40 - BÀI TẬP MỞ RỘNG 3
 * Nguyễn Lê Bảo Long - MSSV 2312678
 *
 * Dashboard cảm biến và so sánh tài nguyên khi polling:
 * - 2 giây.
 * - 200 mili giây.
 *
 * DHT22: GPIO14
 * LCD1602: SDA GPIO41, SCL GPIO40
 * LDR: GPIO2
 * Biến trở: GPIO1
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ArduinoJson.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "logic.h"
#include "dashboard.h"

DHT dht(14, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);
WebServer server(80);

// Lưu tối đa 60 mẫu trong RAM.
// Khi đầy, mẫu mới thay thế mẫu cũ nhất.
History<60> history;

// Mẫu cảm biến gần nhất.
Sample cur = {0, NAN, NAN, NAN, 0};

// Đếm yêu cầu API để tính số yêu cầu mỗi giây.
uint32_t sensorRequests = 0;
uint32_t historyRequests = 0;

bool webStarted = false;
bool wifiWasConnected = false;

// Thông tin đo CPU.
float cpu[portNUM_PROCESSORS];
bool cpuReady = false;
bool haveBaseline = false;
uint32_t cpuStampMs = 0;

// Lấy kiểu bộ đếm trực tiếp từ TaskStatus_t.
// Không phụ thuộc macro configRUN_TIME_COUNTER_TYPE.
using RuntimeCounter = decltype(TaskStatus_t{}.ulRunTimeCounter);

RuntimeCounter previousTotal = 0;
RuntimeCounter previousIdle[portNUM_PROCESSORS] = {};

// Dùng bộ đệm cố định để thao tác đo không tự cấp phát heap.
TaskStatus_t taskStats[48];

// Chuyển giá trị hữu hạn thành số JSON.
// Mẫu lỗi NaN hoặc vô cực được gửi dưới dạng null.
void jsonNumber(
    JsonObject object,
    const char* key,
    float value
) {
  if (std::isfinite(value)) {
    object[key] = roundf(value * 10.0f) / 10.0f;
  } else {
    object[key] = nullptr;
  }
}

// Chuyển một mẫu cảm biến thành đối tượng JSON.
void addSample(JsonObject object, const Sample& sample) {
  object["uptime"] = sample.uptime_s;
  jsonNumber(object, "temp", sample.temp);
  jsonNumber(object, "hum", sample.hum);
  jsonNumber(object, "lux", sample.lux);
  object["pot"] = sample.pot;
}

// Gửi JSON và yêu cầu trình duyệt không dùng dữ liệu cache.
void sendJson(JsonDocument& document) {
  String output;
  serializeJson(document, output);

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", output);
}

// API trả về mẫu cảm biến mới nhất.
void handleSensors() {
  sensorRequests++;

  JsonDocument document;
  addSample(document.to<JsonObject>(), cur);
  document["uptime"] = millis() / 1000;

  sendJson(document);
}

// API trả lịch sử từ mẫu cũ nhất đến mẫu mới nhất.
void handleHistory() {
  historyRequests++;

  JsonDocument document;
  JsonArray samples = document.to<JsonArray>();

  for (size_t i = 0; i < history.count; i++) {
    addSample(samples.add<JsonObject>(), history.at(i));
  }

  sendJson(document);
}

// Đo tải CPU từ thời gian chạy của task Idle từng lõi.
// Lần đầu chỉ lưu mốc nền, chưa có phần trăm CPU.
void updateCpu() {
  cpuStampMs = millis();

#if configUSE_TRACE_FACILITY && configGENERATE_RUN_TIME_STATS

  RuntimeCounter total = 0;
  RuntimeCounter idle[portNUM_PROCESSORS] = {};
  bool found[portNUM_PROCESSORS] = {};

  // Chụp thống kê các task đang tồn tại.
  const UBaseType_t taskCount =
      uxTaskGetSystemState(taskStats, 48, &total);

  if (taskCount == 0) {
    cpuReady = false;
    haveBaseline = false;
    return;
  }

  // Tìm bộ đếm thời gian Idle của từng lõi CPU.
  for (UBaseType_t j = 0; j < taskCount; j++) {
    for (int core = 0; core < portNUM_PROCESSORS; core++) {
      if (taskStats[j].xHandle ==
          xTaskGetIdleTaskHandleForCore(core)) {
        idle[core] = taskStats[j].ulRunTimeCounter;
        found[core] = true;
      }
    }
  }

  // Thiếu thống kê của một lõi thì không xuất số đo giả.
  for (int core = 0; core < portNUM_PROCESSORS; core++) {
    if (!found[core]) {
      cpuReady = false;
      haveBaseline = false;
      return;
    }
  }

  // Ép về kiểu bộ đếm để giữ đúng phép trừ unsigned khi tràn.
  const RuntimeCounter elapsed =
      static_cast<RuntimeCounter>(total - previousTotal);

  cpuReady = haveBaseline && elapsed > 0;

  for (int core = 0; core < portNUM_PROCESSORS; core++) {
    const RuntimeCounter idleElapsed =
        static_cast<RuntimeCounter>(
            idle[core] - previousIdle[core]
        );

    cpu[core] = cpuReady
        ? cpuPercent(idleElapsed, elapsed)
        : NAN;

    previousIdle[core] = idle[core];
  }

  previousTotal = total;
  haveBaseline = true;

#else

  // Nếu framework không bật thống kê runtime,
  // gửi null thay vì tự tạo một giá trị CPU.
  cpuReady = false;
  haveBaseline = false;

#endif
}

// API cung cấp CPU, heap và số lượng yêu cầu cảm biến.
void handleMetrics() {
  JsonDocument document;

  document["uptime"] = millis() / 1000;
  document["heap_free"] = ESP.getFreeHeap();
  document["heap_min_boot"] = ESP.getMinFreeHeap();
  document["sensor_requests"] = sensorRequests;
  document["history_requests"] = historyRequests;

  JsonArray cores =
      document["cpu_cores_pct"].to<JsonArray>();

  float sum = 0.0f;

  for (int core = 0; core < portNUM_PROCESSORS; core++) {
    if (cpuReady) {
      cores.add(cpu[core]);
      sum += cpu[core];
    } else {
      cores.add(nullptr);
    }
  }

  if (cpuReady) {
    document["cpu_avg_pct"] = sum / portNUM_PROCESSORS;
  } else {
    document["cpu_avg_pct"] = nullptr;
  }

  document["cpu_stamp_ms"] = cpuStampMs;
  document["cpu_window_ms"] = 5000;

  sendJson(document);
}

// Đọc cảm biến theo chu kỳ 2 giây.
// Polling nhanh hơn không làm tăng tần suất đọc DHT22.
void readSensors(uint32_t now) {
  cur = {
    now / 1000,
    validTemp(dht.readTemperature()),
    validHum(dht.readHumidity()),
    luxFromAdc(analogRead(2)),
    analogRead(1)
  };

  history.push(cur);

  // Chuẩn bị chuỗi hiển thị LCD.
  char temperature[16];
  char humidity[16];
  char line[40];

  csvNumber(temperature, sizeof(temperature), cur.temp);
  csvNumber(humidity, sizeof(humidity), cur.hum);

  snprintf(
      line,
      sizeof(line),
      "T:%s H:%s",
      temperature[0] ? temperature : "--",
      humidity[0] ? humidity : "--"
  );

  // Xóa dòng cũ trước khi ghi để tránh ký tự thừa.
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(String(line).substring(0, 16));
}

// Quản lý WiFi và mở server sau khi kết nối thành công.
void pollNetwork(uint32_t now) {
  static uint32_t lastRetry = 0;

  bool connected = WiFi.status() == WL_CONNECTED;

  if (connected && !wifiWasConnected) {
    if (!webStarted) {
      server.begin();
      webStarted = true;
    }

    lcd.setCursor(0, 0);
    lcd.print("                ");
    lcd.setCursor(0, 0);
    lcd.print(WiFi.localIP());

    Serial.print("WiFi OK: ");
    Serial.println(WiFi.localIP());
    Serial.println("Dashboard: http://localhost:8180");
  }

  if (!connected && uint32_t(now - lastRetry) >= 10000) {
    lastRetry = now;
    WiFi.reconnect();
  }

  wifiWasConnected = connected;

  if (connected && webStarted) {
    server.handleClient();
  }
}

void setup() {
  Serial.begin(115200);

  dht.begin();

  // Bus I2C cho LCD.
  Wire.begin(41, 40);
  lcd.init();
  lcd.backlight();
  lcd.print("Ket noi WiFi...");

  // ADC 12 bit: giá trị từ 0 đến 4095.
  analogReadResolution(12);

  for (int core = 0; core < portNUM_PROCESSORS; core++) {
    cpu[core] = NAN;
  }

  // Đăng ký các đường dẫn web.
  server.on("/", HTTP_GET, []() {
    server.send_P(
        200,
        "text/html; charset=utf-8",
        PAGE
    );
  });

  server.on("/api/sensors", HTTP_GET, handleSensors);
  server.on("/api/history", HTTP_GET, handleHistory);
  server.on("/api/metrics", HTTP_GET, handleMetrics);

  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });

  // Khởi tạo WiFi trước khi mở HTTP server.
  WiFi.mode(WIFI_STA);
  WiFi.begin("Wokwi-GUEST", "", 6);

  updateCpu();

  Serial.println("Dang ket noi Wokwi-GUEST...");
}

void loop() {
  const uint32_t now = millis();

  pollNetwork(now);

  // Lấy mẫu và lưu lịch sử mỗi 2 giây.
  static uint32_t lastSample = 0;

  if (uint32_t(now - lastSample) >= 2000) {
    lastSample = now;
    readSensors(now);
  }

  // Cập nhật thống kê CPU mỗi 5 giây.
  static uint32_t lastCpu = 0;

  if (uint32_t(now - lastCpu) >= 5000) {
    lastCpu = now;
    updateCpu();
  }

  // Nhường thời gian cho bộ lập lịch và task Idle.
  delay(1);
}