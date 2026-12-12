/*
 * LAB 36 - BÀI MỞ RỘNG 2 - Nguyễn Lê Bảo Long - 2312678
 * Đặt tên file theo ngày RTC: /log_YYYYMMDD.csv; tự đổi file khi qua ngày.
 * File main.cpp: luồng chương trình và xử lý cảm biến/file/lệnh.
 */
// VARIANT chọn phần mã được biên dịch: 1=RTC, 2=file theo ngày, 3=web CSV.
#define VARIANT 2
// Each extension is a standalone PlatformIO project. See VARIANT below.
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <DHT.h>
#include "logic.h"
#if VARIANT < 3
#include "rtc_clock.h"
#else
#include <WiFi.h>
#include <WebServer.h>
WebServer server(80);
unsigned long lastWiFiAttempt=0;
bool wifiWasConnected=false;
#endif

// Ánh xạ SPI: CS10, MOSI11, SCK12, MISO13; phải khớp diagram.json.
constexpr uint8_t SD_CS=10, SD_MOSI=11, SD_SCK=12, SD_MISO=13;
constexpr uint8_t DHT_PIN=14, LED_PIN=17, BTN_PIN=4;
// Chu kỳ ghi 5 giây; LED chớp ngắn chỉ sau khi dòng CSV được ghi đủ byte.
constexpr unsigned long LOG_MS=5000;
DHT dht(DHT_PIN,DHT22);
bool sdOk=false, ledActive=false;
unsigned long lastLog=0, ledSince=0;

// Tiêu đề CSV: bài 1/2 thêm timestamp; bài 3 giữ ba cột như bài gốc.
const char* csvHeader() {
#if VARIANT < 3
  return "timestamp,uptime_s,temperature_c,humidity_pct\n";
#else
  return "uptime_s,temperature_c,humidity_pct\n";
#endif
}

// Chọn đường dẫn ứng với biến thể. Bài 2 lấy ngày và timestamp từ cùng một lần đọc RTC để tránh lệch ngày ở nửa đêm.
bool currentPath(char* path, size_t size, ClockStamp* captured=nullptr) {
#if VARIANT < 3
  ClockStamp t;
  if(!readClock(t)) { Serial.println("RTC loi/chua dat gio: bo qua thao tac. Dung TIME YYYY-MM-DD HH:MM:SS"); return false; }
  if(captured) *captured=t;
#if VARIANT == 2
  dailyName(t,path,size);
#else
  snprintf(path,size,"/log.csv");
#endif
#else
  (void)captured; snprintf(path,size,"/log.csv");
#endif
  return true;
}

// Mở FILE_APPEND để tạo file nếu chưa có; chỉ ghi tiêu đề khi file rỗng, rồi đóng ngay.
bool ensureHeader(const char* path) {
  if(!sdOk) return false;
  // FILE_APPEND giữ các dòng cũ và ghi tiếp ở cuối file.
  File f=SD.open(path,FILE_APPEND);
  if(!f){Serial.printf("Khong mo duoc %s\n",path);return false;}
  bool ok=true;
  if(f.size()==0) ok=f.print(csvHeader())==strlen(csvHeader());
  f.close();
  if(!ok) Serial.println("Loi ghi tieu de CSV");
  return ok;
}

// Đọc file hiện tại theo từng khối 256 byte và in ra Serial; không nạp cả file vào RAM.
void dumpFile() {
  if(!sdOk){Serial.println("SD chua san sang");return;}
  char path[32]; if(!currentPath(path,sizeof(path)))return;
  File f=SD.open(path,FILE_READ);
  if(!f){Serial.printf("Chua co file %s; cho chu ky ghi 5 s\n",path);return;}
  Serial.printf("----- %s (%u bytes) -----\n",path,(unsigned)f.size());
  uint8_t buffer[256];
  while(f.available()){size_t n=f.read(buffer,sizeof(buffer)); if(!n)break; Serial.write(buffer,n); yield();}
  f.close(); Serial.println("----- het -----");
}

// Lệnh ls: duyệt thư mục gốc thẻ SD để kiểm tra tên và kích thước các file đã tạo.
void listRoot() {
  if(!sdOk){Serial.println("SD chua san sang");return;}
  File root=SD.open("/");
  if(!root || !root.isDirectory()){Serial.println("Khong mo duoc thu muc goc");return;}
  for(File e=root.openNextFile();e;e=root.openNextFile()) {
    Serial.printf("%s %u bytes\n",e.name(),(unsigned)e.size()); e.close(); yield();
  }
  root.close();
}

// Một chu kỳ ghi: đọc DHT22 → kiểm tra mẫu → chọn file/giờ → tạo dòng CSV → ghi nối và đóng file.
void logSample() {
  if(!sdOk)return;
  float h=dht.readHumidity(), c=dht.readTemperature();
  // Không ghi mẫu lỗi/NaN vào CSV; chờ chu kỳ sau để thử đọc lại.
  if(!validMeasurement(c,h)){Serial.println("DHT loi: bo qua mau, khong ghi NaN");return;}
  ClockStamp t{}; char path[32], row[128];
  if(!currentPath(path,sizeof(path),&t) || !ensureHeader(path))return;
#if VARIANT < 3
  char stamp[32]; timestamp(t,stamp,sizeof(stamp));
  snprintf(row,sizeof(row),"%s,%lu,%.1f,%.1f\n",stamp,(unsigned long)(millis()/1000),c,h);
#else
  snprintf(row,sizeof(row),"%lu,%.1f,%.1f\n",(unsigned long)(millis()/1000),c,h);
#endif
  // FILE_APPEND giữ các dòng cũ và ghi tiếp ở cuối file.
  File f=SD.open(path,FILE_APPEND);
  if(!f){Serial.println("Khong mo duoc file de ghi");return;}
  // So sánh số byte thực ghi; đóng file giúp giảm nguy cơ mất dữ liệu, không bảo đảm chống mọi lỗi mất điện.
  bool ok=f.print(row)==strlen(row); f.close();
  if(!ok){Serial.println("Loi ghi CSV/thieu byte");return;}
  Serial.printf("Ghi %s: %s",path,row);
  digitalWrite(LED_PIN,HIGH);ledActive=true;ledSince=millis();
}

// Xử lý lệnh Serial. TIME viết hoa đặt RTC; time viết thường chỉ xem giờ. clear xóa dữ liệu file hiện tại.
void handleCommand(const char* cmd) {
  if(!strcmp(cmd,"dump"))dumpFile();
  else if(!strcmp(cmd,"ls"))listRoot();
  else if(!strcmp(cmd,"clear")) {
    if(!sdOk){Serial.println("SD chua san sang");return;}
    char path[32]; if(!currentPath(path,sizeof(path)))return;
    if(SD.exists(path) && !SD.remove(path)){Serial.println("Khong xoa duoc file");return;}
    if(ensureHeader(path))Serial.printf("Da xoa du lieu %s; giu tieu de\n",path);
  }
#if VARIANT < 3
  else if(!strncmp(cmd,"TIME ",5)) {
    ClockStamp t;
    if(!parseStamp(cmd+5,t)){Serial.println("Gio khong hop le. TIME YYYY-MM-DD HH:MM:SS (2000..2099, gio Viet Nam)");return;}
    if(setClock(t))Serial.println("Da dat RTC theo gio Viet Nam UTC+07:00");
    else Serial.println("Khong ghi duoc RTC");
  }
  else if(!strcmp(cmd,"time")) {
    ClockStamp t; char stamp[32];
    if(readClock(t)){timestamp(t,stamp,sizeof(stamp));Serial.println(stamp);}
    else Serial.println("RTC khong hop le");
  }
#endif
  else Serial.println("Lenh: dump | ls | clear" 
#if VARIANT < 3
    " | time | TIME YYYY-MM-DD HH:MM:SS"
#endif
  );
}

// Gom ký tự thành dòng kết thúc bằng Enter; bỏ CR và loại cả dòng quá dài để tránh chạy lệnh bị cắt.
void pollSerial() {
  static char line[96]; static size_t used=0; static bool overflow=false;
  while(Serial.available()) {
    char c=Serial.read();
    if(c=='\r')continue;
    if(c=='\n') {
      if(overflow)Serial.println("Lenh qua dai: da bo");
      else if(used){line[used]=0;handleCommand(line);}
      used=0;overflow=false;
    } else if(!overflow) {
      if(used<sizeof(line)-1)line[used++]=c;else overflow=true;
    }
  }
}

// Nút DUMP dùng INPUT_PULLUP: nhấn là LOW. Chờ mức ổn định 50 ms, chỉ xử lý cạnh nhấn.
void pollButton() {
  static int rawLast=HIGH,stable=HIGH;static unsigned long changed=0;
  int raw=digitalRead(BTN_PIN);
  if(raw!=rawLast){rawLast=raw;changed=millis();}
  if(raw!=stable && millis()-changed>=50){stable=raw;if(stable==LOW)dumpFile();}
}

#if VARIANT == 3
// Chỉ biên dịch cho bài 3: tạo HTTP server, trang chủ và hai đường dẫn đọc/tải CSV từ thẻ SD.
void startWeb() {
  server.on("/",HTTP_GET,[](){
    server.send(200,"text/html; charset=utf-8",
      "<!doctype html><html lang='vi'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>Lab 36 - CSV</title><body style='font:18px system-ui;max-width:650px;margin:60px auto;padding:20px'>"
      "<h1>Data logger DHT22</h1><p>Ghi nhiet do va do am moi 5 giay.</p>"
      "<p><a href='/download'>Tai log.csv</a></p><p><a href='/csv'>Xem CSV</a></p></body></html>");
  });
  // Hàm dùng chung cho /csv và /download; kiểm tra thẻ SD/file trước khi trả nội dung.
  auto serveCSV=[](){
    if(!sdOk){server.send(503,"text/plain","SD chua san sang");return;}
    File f=SD.open("/log.csv",FILE_READ);
    if(!f){server.send(404,"text/plain","Chua co log.csv; cho chu ky ghi");return;}
    // Header attachment yêu cầu trình duyệt tải về với tên log.csv.
    if(server.uri()=="/download")server.sendHeader("Content-Disposition","attachment; filename=\"log.csv\"");
    server.sendHeader("Cache-Control","no-store");
    // Truyền trực tiếp nội dung file ra HTTP, rồi đóng file; không sao chép toàn bộ CSV sang String.
    server.streamFile(f,"text/csv");f.close();
  };
  server.on("/download",HTTP_GET,serveCSV);server.on("/csv",HTTP_GET,serveCSV);
  server.onNotFound([](){server.send(404,"text/plain","Not found");});
  server.begin();
  WiFi.mode(WIFI_STA);WiFi.begin("Wokwi-GUEST","");lastWiFiAttempt=millis();
  Serial.println("Dang ket noi Wokwi-GUEST; viec ghi SD van tiep tuc");
}
// Phục vụ HTTP và thử nối lại WiFi mỗi 10 giây; không dùng vòng while chờ kết nối trước khi ghi SD.
void pollWeb() {
  bool connected=WiFi.status()==WL_CONNECTED;
  if(connected && !wifiWasConnected){Serial.print("WiFi OK: ");Serial.println(WiFi.localIP());Serial.println("Web: http://localhost:8180 | /download | /csv");}
  wifiWasConnected=connected;
  if(!connected && millis()-lastWiFiAttempt>=10000){lastWiFiAttempt=millis();WiFi.reconnect();}
  server.handleClient();
}
#endif

// Khởi tạo chân, DHT22 và SPI/thẻ SD; bài 1/2 khởi tạo RTC, bài 3 khởi động web/WiFi.
void setup() {
  Serial.begin(115200);pinMode(LED_PIN,OUTPUT);digitalWrite(LED_PIN,LOW);pinMode(BTN_PIN,INPUT_PULLUP);
  // SPI.begin nhận thứ tự SCK, MISO, MOSI, SS; SD.begin chọn chân CS.
  dht.begin();SPI.begin(SD_SCK,SD_MISO,SD_MOSI,SD_CS);sdOk=SD.begin(SD_CS);
  Serial.println(sdOk?"The SD san sang":"Khong khoi tao duoc the SD");
#if VARIANT < 3
  Wire.begin(41,40);
  Serial.println(rtcPresent()?"RTC DS1307: tim thay":"RTC DS1307: khong tim thay");
  handleCommand("time");
#else
  startWeb();
#endif
  Serial.println("Go help de xem lenh. Ghi moi 5 s; nut DUMP in file hien tai.");
  lastLog=millis();
}

// Lần lượt phục vụ Serial/nút/web; dùng millis() để ghi mỗi 5 giây và tắt LED sau 100 ms.
void loop() {
  pollSerial();pollButton();
#if VARIANT == 3
  pollWeb();
#endif
  // Hiệu thời gian unsigned vẫn dùng được khi millis() tràn; mỗi vòng chỉ ghi tối đa một mẫu.
  if(millis()-lastLog>=LOG_MS){lastLog=millis();logSample();}
  if(ledActive && millis()-ledSince>=100){digitalWrite(LED_PIN,LOW);ledActive=false;}
}
