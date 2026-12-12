/*
 * LAB 36 - BÀI TẬP MỞ RỘNG 3
 * Nguyễn Lê Bảo Long - 2312678
 *
 * Đọc DHT22 mỗi 5 giây, ghi vào thẻ microSD.
 * Cung cấp trang web để xem và tải file CSV.
 */

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <DHT.h>
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>
#include <string.h>

// Chân kết nối thẻ microSD qua SPI.
constexpr uint8_t SD_CS   = 10;
constexpr uint8_t SD_MOSI = 11;
constexpr uint8_t SD_SCK  = 12;
constexpr uint8_t SD_MISO = 13;

// Cảm biến, LED và nút nhấn.
constexpr uint8_t DHT_PIN = 14;
constexpr uint8_t LED_PIN = 17;
constexpr uint8_t BTN_PIN = 4;

constexpr unsigned long LOG_MS = 5000;
constexpr unsigned long WIFI_RETRY_MS = 10000;

const char* CSV_PATH = "/log.csv";
const char* CSV_HEADER =
    "uptime_s,temperature_c,humidity_pct\n";

DHT dht(DHT_PIN, DHT22);
WebServer server(80);

bool sdOk = false;
bool ledActive = false;
bool wifiWasConnected = false;
bool webStarted = false;

unsigned long lastLog = 0;
unsigned long ledSince = 0;
unsigned long lastWiFiAttempt = 0;

// Tạo file nếu chưa có, chỉ ghi tiêu đề khi file rỗng.
bool ensureHeader() {
  if (!sdOk) return false;

  File file = SD.open(CSV_PATH, FILE_APPEND);

  if (!file) {
    Serial.println("Khong mo duoc log.csv");
    return false;
  }

  bool ok = true;

  if (file.size() == 0) {
    ok = file.print(CSV_HEADER) == strlen(CSV_HEADER);
  }

  file.close();

  if (!ok) {
    Serial.println("Loi ghi tieu de CSV");
  }

  return ok;
}

// Đọc cảm biến và ghi nối một dòng CSV, sau đó đóng file.
void logSample() {
  if (!sdOk) return;

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (!isfinite(temperature) || !isfinite(humidity) ||
      temperature < -40.0f || temperature > 80.0f ||
      humidity < 0.0f || humidity > 100.0f) {
    Serial.println("DHT loi: bo qua mau");
    return;
  }

  if (!ensureHeader()) return;

  char row[96];

  snprintf(
      row, sizeof(row),
      "%lu,%.1f,%.1f\n",
      (unsigned long)(millis() / 1000),
      temperature,
      humidity
  );

  File file = SD.open(CSV_PATH, FILE_APPEND);

  if (!file) {
    Serial.println("Khong mo duoc file de ghi");
    return;
  }

  bool ok = file.print(row) == strlen(row);
  file.close();

  if (!ok) {
    Serial.println("Loi ghi CSV/thieu byte");
    return;
  }

  // In riêng từng dòng để Terminal không bị lệch bậc thang.
  Serial.printf(
      "Ghi %s: %lu,%.1f,%.1f\r\n",
      CSV_PATH,
      (unsigned long)(millis() / 1000),
      temperature,
      humidity
  );

  digitalWrite(LED_PIN, HIGH);
  ledActive = true;
  ledSince = millis();
}

// In nội dung file CSV ra Serial.
void dumpFile() {
  if (!sdOk) {
    Serial.println("SD chua san sang");
    return;
  }

  File file = SD.open(CSV_PATH, FILE_READ);

  if (!file) {
    Serial.println("Chua co log.csv; cho chu ky ghi 5 giay");
    return;
  }

  Serial.printf(
      "----- %s (%u bytes) -----\r\n",
      CSV_PATH,
      (unsigned)file.size()
  );

  while (file.available()) {
    int c = file.read();
    if (c < 0) break;

    // CSV lưu LF; Terminal được xuất CRLF cho dễ đọc.
    if (c == '\n') {
      Serial.println();
    } else if (c != '\r') {
      Serial.write((uint8_t)c);
    }

    yield();
  }

  file.close();
  Serial.println("----- het -----");
}

// Liệt kê các file trong thư mục gốc của thẻ SD.
void listRoot() {
  if (!sdOk) {
    Serial.println("SD chua san sang");
    return;
  }

  File root = SD.open("/");

  if (!root || !root.isDirectory()) {
    Serial.println("Khong mo duoc thu muc goc");
    return;
  }

  File entry = root.openNextFile();

  while (entry) {
    Serial.printf(
        "%s %u bytes\r\n",
        entry.name(),
        (unsigned)entry.size()
    );

    entry.close();
    entry = root.openNextFile();
    yield();
  }

  root.close();
}

// Xóa dữ liệu cũ và tạo lại tiêu đề CSV.
void clearLog() {
  if (!sdOk) {
    Serial.println("SD chua san sang");
    return;
  }

  if (SD.exists(CSV_PATH) && !SD.remove(CSV_PATH)) {
    Serial.println("Khong xoa duoc log.csv");
    return;
  }

  if (ensureHeader()) {
    Serial.println("Da xoa du lieu log.csv; giu tieu de");
  }
}

// Các lệnh dùng trong Serial Monitor.
void handleCommand(const char* command) {
  if (strcmp(command, "dump") == 0) {
    dumpFile();
  } else if (strcmp(command, "ls") == 0) {
    listRoot();
  } else if (strcmp(command, "clear") == 0) {
    clearLog();
  } else {
    Serial.println("Lenh: dump | ls | clear | help");
  }
}

// Nhận cả CR và LF: Enter hoặc Ctrl + J đều dùng được.
// Với CRLF, ký tự kết thúc thứ hai tạo dòng rỗng và được bỏ qua.
void pollSerial() {
  static char line[96];
  static size_t used = 0;
  static bool overflow = false;

  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\r' || c == '\n') {
      if (overflow) {
        Serial.println("Lenh qua dai: da bo");
      } else if (used > 0) {
        line[used] = '\0';
        handleCommand(line);
      }

      used = 0;
      overflow = false;
    } else if (c == '\b' || c == 127) {
      if (!overflow && used > 0) {
        used--;
      }
    } else if (!overflow) {
      if (used < sizeof(line) - 1) {
        line[used++] = c;
      } else {
        overflow = true;
      }
    }
  }
}

// Chống dội nút DUMP 50 ms, chỉ xử lý một lần mỗi lần nhấn.
void pollButton() {
  static int rawLast = HIGH;
  static int stable = HIGH;
  static unsigned long changed = 0;

  int raw = digitalRead(BTN_PIN);

  if (raw != rawLast) {
    rawLast = raw;
    changed = millis();
  }

  if (raw != stable && millis() - changed >= 50) {
    stable = raw;

    if (stable == LOW) {
      dumpFile();
    }
  }
}

// Truyền trực tiếp file SD qua HTTP, không nạp cả file vào RAM.
void serveCSV(bool download) {
  if (!sdOk) {
    server.send(503, "text/plain; charset=utf-8",
                "SD chua san sang");
    return;
  }

  File file = SD.open(CSV_PATH, FILE_READ);

  if (!file) {
    server.send(404, "text/plain; charset=utf-8",
                "Chua co log.csv; cho chu ky ghi 5 giay");
    return;
  }

  if (download) {
    server.sendHeader(
        "Content-Disposition",
        "attachment; filename=\"log.csv\""
    );
  } else {
    server.sendHeader(
        "Content-Disposition",
        "inline; filename=\"log.csv\""
    );
  }

  server.sendHeader("Cache-Control", "no-store");

  // Dùng text/plain cho trang xem để trình duyệt hiện nội dung.
  server.streamFile(
      file,
      download ? "text/csv" : "text/plain; charset=utf-8"
  );

  file.close();
}

// Đăng ký các đường dẫn và khởi tạo WiFi.
// Chỉ mở HTTP server khi WiFi đã kết nối trong pollWeb().
void startWeb() {
  server.on("/", HTTP_GET, []() {
    server.send(
        200,
        "text/html; charset=utf-8",
        R"HTML(
<!doctype html>
<html lang="vi">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Lab 36 - Data logger</title>
  <style>
    body {
      font: 18px system-ui;
      max-width: 650px;
      margin: 60px auto;
      padding: 20px;
    }
    a {
      display: inline-block;
      margin: 8px 12px 8px 0;
      padding: 12px 18px;
      background: #167341;
      color: white;
      border-radius: 8px;
      text-decoration: none;
    }
  </style>
</head>
<body>
  <h1>Data logger DHT22</h1>
  <p>Nguyễn Lê Bảo Long — 2312678</p>
  <p>Ghi nhiệt độ và độ ẩm vào thẻ microSD mỗi 5 giây.</p>
  <a href="/csv" target="_blank">Xem CSV</a>
  <a href="/download">Tải log.csv</a>
</body>
</html>
)HTML"
    );
  });

  server.on("/csv", HTTP_GET, []() {
    serveCSV(false);
  });

  server.on("/download", HTTP_GET, []() {
    serveCSV(true);
  });

  server.onNotFound([]() {
    server.send(404, "text/plain; charset=utf-8",
                "Khong tim thay trang");
  });

  // Khởi tạo WiFi trước khi mở server để tránh Invalid mbox.
  WiFi.mode(WIFI_STA);
  WiFi.begin("Wokwi-GUEST", "", 6);
  lastWiFiAttempt = millis();

  Serial.println("Dang ket noi Wokwi-GUEST...");
  Serial.println("Viec ghi SD van tiep tuc khi cho WiFi");
}

// Phục vụ web khi có mạng; thử kết nối lại mỗi 10 giây.
void pollWeb() {
  bool connected = WiFi.status() == WL_CONNECTED;

  if (connected && !wifiWasConnected) {
    if (!webStarted) {
      server.begin();
      webStarted = true;
    }

    Serial.print("WiFi OK: ");
    Serial.println(WiFi.localIP());
    Serial.println("Web: http://localhost:8180");
  }

  wifiWasConnected = connected;

  if (!connected &&
      millis() - lastWiFiAttempt >= WIFI_RETRY_MS) {
    lastWiFiAttempt = millis();
    Serial.println("Dang thu ket noi lai WiFi...");
    WiFi.reconnect();
  }

  if (connected && webStarted) {
    server.handleClient();
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  pinMode(BTN_PIN, INPUT_PULLUP);

  dht.begin();

  // SPI.begin: SCK, MISO, MOSI, SS.
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  sdOk = SD.begin(SD_CS);

  Serial.println(
      sdOk ? "The SD san sang"
           : "Khong khoi tao duoc the SD"
  );

  if (sdOk) {
    ensureHeader();
  }

  startWeb();

  Serial.println("Lenh: dump | ls | clear | help");
  Serial.println("Ghi moi 5 giay; nhan DUMP de xem file");

  lastLog = millis();
}

void loop() {
  pollSerial();
  pollButton();
  pollWeb();

  unsigned long now = millis();

  if (now - lastLog >= LOG_MS) {
    lastLog = now;
    logSample();
  }

  if (ledActive && millis() - ledSince >= 100) {
    digitalWrite(LED_PIN, LOW);
    ledActive = false;
  }
}