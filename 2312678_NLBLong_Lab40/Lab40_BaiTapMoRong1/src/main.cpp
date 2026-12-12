/*
 * LAB 40 – BÀI TẬP MỞ RỘNG 1
 * Nguyễn Lê Bảo Long – MSSV 2312678
 *
 * Yêu cầu: Thêm chức năng tải lịch sử cảm biến dạng CSV.
 *
 * Cách hoạt động:
 * - ESP32 đọc DHT22, LDR và biến trở mỗi 2 giây.
 * - Lưu tối đa 60 mẫu trong bộ đệm vòng trên RAM.
 * - Khi đầy, mẫu mới ghi đè mẫu cũ nhất.
 * - Trình duyệt hỏi API mỗi 2 giây để cập nhật dashboard.
 * - Nhấn “Tải lịch sử CSV” để gọi /api/history.csv.
 * - ESP32 xuất các mẫu từ cũ đến mới thành file history.csv.
 * - CSV gồm: uptime_s, temperature_c, humidity_pct, lux, pot_adc.
 * - Giá trị cảm biến lỗi được để trống trong CSV.
 * - Lịch sử mất khi ESP32 khởi động lại.
 *
 * Kiểm thử:
 * - Chạy mô phỏng, thay đổi nhiệt độ DHT22.
 * - Chờ biểu đồ ghi nhận thay đổi rồi tải lịch sử CSV.
 * - Mở file bằng Excel, kiểm tra tiêu đề và các dòng dữ liệu.
 * - Đối chiếu sự thay đổi nhiệt độ với biểu đồ dashboard.
 */
#define VARIANT 1
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ArduinoJson.h>
#include "logic.h"
#include "dashboard.h"
#if VARIANT == 3
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif
// DHT22 ở GPIO14; LCD I2C 0x27 dùng SDA41/SCL40; HTTP phục vụ trên cổng 80.
DHT dht(14,DHT22);
LiquidCrystal_I2C lcd(0x27,16,2);
WebServer server(80);
// Bộ đệm RAM giữ tối đa 60 mẫu; mẫu mới ghi đè mẫu cũ khi đầy, mất khi khởi động lại.
History<60> history;
Sample cur={0,NAN,NAN,NAN,0};
uint32_t sensorRequests=0,historyRequests=0;
// Làm tròn một chữ số thập phân; NaN/vô cực chuyển thành null để JSON hợp lệ.
void jsonNumber(JsonObject o,const char* key,float value){
 if(std::isfinite(value))o[key]=roundf(value*10)/10.0f;else o[key]=nullptr;
}
// Đưa một mẫu gồm uptime, nhiệt độ, độ ẩm, lux và ADC biến trở vào đối tượng JSON.
void addSample(JsonObject o,const Sample& s){
 o["uptime"]=s.uptime_s;jsonNumber(o,"temp",s.temp);jsonNumber(o,"hum",s.hum);jsonNumber(o,"lux",s.lux);o["pot"]=s.pot;
}
// Tuần tự hóa JSON và tắt cache để trình duyệt luôn nhận dữ liệu mới.
void sendJson(JsonDocument& doc){String out;serializeJson(doc,out);server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",out);}
// API /api/sensors trả mẫu cảm biến gần nhất; đếm số yêu cầu phục vụ phép đo tải.
void handleSensors(){++sensorRequests;JsonDocument doc;addSample(doc.to<JsonObject>(),cur);doc["uptime"]=millis()/1000;sendJson(doc);}
// API /api/history trả lịch sử theo thứ tự từ mẫu cũ nhất đến mẫu mới nhất.
void handleHistory(){++historyRequests;JsonDocument doc;JsonArray arr=doc.to<JsonArray>();for(size_t i=0;i<history.count;++i)addSample(arr.add<JsonObject>(),history.at(i));sendJson(doc);}
#if VARIANT == 1
// BTMR1: tạo CSV từ lịch sử RAM, ô đo lỗi để trống; gửi tên tải history.csv.
void handleCsv(){
 // Snapshot is stable: handlers and sensor acquisition run on the same loop task.
// Tiêu đề CSV có 5 cột; dự trữ bộ nhớ trước, trả HTTP 503 nếu không đủ heap.
 String out="uptime_s,temperature_c,humidity_pct,lux,pot_adc\r\n";
 if(!out.reserve(8192)){server.send(503,"text/plain","Not enough heap");return;}char row[180];
 for(size_t i=0;i<history.count;++i){csvRow(row,sizeof row,history.at(i));out+=row;}
 server.sendHeader("Cache-Control","no-store");
 server.sendHeader("Content-Disposition","attachment; filename=history.csv");
 server.send(200,"text/csv; charset=utf-8",out);
}
#endif
#if VARIANT == 3
float cpu[portNUM_PROCESSORS];
bool cpuReady=false,haveBaseline=false;
uint32_t cpuStampMs=0;
configRUN_TIME_COUNTER_TYPE previousTotal=0,previousIdle[portNUM_PROCESSORS]{};
// Fixed buffer avoids heap allocation by the measurement itself.
// Bộ đệm thống kê task cố định giúp tránh cấp phát heap trong chính thao tác đo.
TaskStatus_t taskStats[48];
// BTMR3: lấy bộ đếm thời gian task Idle từng lõi; tính tải trên chênh lệch hai lần đo.
void updateCpu(){
 cpuStampMs=millis();
#if configUSE_TRACE_FACILITY && configGENERATE_RUN_TIME_STATS
 configRUN_TIME_COUNTER_TYPE total=0,idle[portNUM_PROCESSORS]{};
 bool found[portNUM_PROCESSORS]{};
// Lấy ảnh chụp thống kê FreeRTOS; thiếu dữ liệu thì đánh dấu CPU chưa sẵn sàng.
 const UBaseType_t n=uxTaskGetSystemState(taskStats,48,&total);
 if(!n){cpuReady=false;haveBaseline=false;return;}
 for(UBaseType_t j=0;j<n;++j)for(int c=0;c<portNUM_PROCESSORS;++c)
  if(taskStats[j].xHandle==xTaskGetIdleTaskHandleForCore(c)){idle[c]=taskStats[j].ulRunTimeCounter;found[c]=true;}
 for(int c=0;c<portNUM_PROCESSORS;++c)if(!found[c]){cpuReady=false;haveBaseline=false;return;}
 // Unsigned subtraction handles a single run-time counter rollover.
// Phép trừ unsigned xử lý một lần tràn bộ đếm; lần đầu chỉ lưu mốc nền.
 const configRUN_TIME_COUNTER_TYPE dt=total-previousTotal;
 cpuReady=haveBaseline && dt>0;
 for(int c=0;c<portNUM_PROCESSORS;++c){
  const configRUN_TIME_COUNTER_TYPE di=idle[c]-previousIdle[c];
  cpu[c]=cpuReady?cpuPercent(di,dt):NAN;previousIdle[c]=idle[c];
 }
 previousTotal=total;haveBaseline=true;
#else
 cpuReady=false;
#endif
}
// API /api/metrics trả CPU từng lõi/trung bình, heap hiện tại, heap tối thiểu và bộ đếm API.
void handleMetrics(){
 JsonDocument doc;doc["uptime"]=millis()/1000;doc["heap_free"]=ESP.getFreeHeap();doc["heap_min_boot"]=ESP.getMinFreeHeap();doc["sensor_requests"]=sensorRequests;doc["history_requests"]=historyRequests;
 JsonArray arr=doc["cpu_cores_pct"].to<JsonArray>();float sum=0;
 for(int c=0;c<portNUM_PROCESSORS;++c){if(cpuReady){arr.add(cpu[c]);sum+=cpu[c];}else arr.add(nullptr);}
 if(cpuReady)doc["cpu_avg_pct"]=sum/portNUM_PROCESSORS;else doc["cpu_avg_pct"]=nullptr;
 doc["cpu_stamp_ms"]=cpuStampMs;doc["cpu_window_ms"]=5000;sendJson(doc);
}
#endif
// Khởi tạo Serial, cảm biến, LCD, ADC 12 bit, WiFi và đăng ký các đường dẫn web.
void setup(){
 Serial.begin(115200);dht.begin();Wire.begin(41,40);lcd.init();lcd.backlight();lcd.print("Ket noi WiFi...");
 analogReadResolution(12);
// Mạng mô phỏng Wokwi-GUEST không có mật khẩu; khởi tạo trước khi mở server.
 WiFi.begin("Wokwi-GUEST","");
 server.on("/",HTTP_GET,[](){server.send_P(200,"text/html; charset=utf-8",PAGE);});
 server.on("/api/sensors",HTTP_GET,handleSensors);server.on("/api/history",HTTP_GET,handleHistory);
#if VARIANT == 1
 server.on("/api/history.csv",HTTP_GET,handleCsv);
#endif
#if VARIANT == 3
 for(int c=0;c<portNUM_PROCESSORS;++c)cpu[c]=NAN;
 updateCpu();server.on("/api/metrics",HTTP_GET,handleMetrics);
#endif
 server.onNotFound([](){server.send(404,"text/plain","Not found");});server.begin();
 Serial.println("Dashboard: http://localhost:8180");
}
// Phục vụ HTTP liên tục, đọc cảm biến mỗi 2 giây; thử nối lại WiFi mỗi 10 giây.
void loop(){
 server.handleClient();const uint32_t now=millis();
 static uint32_t lastSample=0,lastRetry=0;static bool connected=false;
 if(WiFi.status()==WL_CONNECTED){if(!connected){connected=true;lcd.clear();lcd.print(WiFi.localIP());Serial.println("WiFi OK");}}
 else {connected=false;if(uint32_t(now-lastRetry)>=10000){lastRetry=now;WiFi.reconnect();}}
// Lịch lấy mẫu độc lập chu kỳ polling: polling nhanh không làm DHT22 bị đọc quá dày.
 if(uint32_t(now-lastSample)>=2000){
  lastSample=now;cur={now/1000,validTemp(dht.readTemperature()),validHum(dht.readHumidity()),luxFromAdc(analogRead(2)),analogRead(1)};
// Lưu mẫu mới vào vòng đệm và cập nhật nhiệt độ/độ ẩm lên LCD.
  history.push(cur);char line[40],t[16],h[16];csvNumber(t,sizeof t,cur.temp);csvNumber(h,sizeof h,cur.hum);
  snprintf(line,sizeof line,"T:%s H:%s",t[0]?t:"--",h[0]?h:"--");lcd.setCursor(0,1);lcd.print("                ");lcd.setCursor(0,1);lcd.print(String(line).substring(0,16));
 }
#if VARIANT == 3
// Cập nhật số đo CPU mỗi 5 giây; tốc độ đo giữ nguyên giữa các chế độ polling.
 static uint32_t lastCpu=0;if(uint32_t(now-lastCpu)>=5000){lastCpu=now;updateCpu();}
#endif
// Nhường CPU cho bộ lập lịch/Idle để phép đo tải có thời gian rảnh thực tế.
 delay(1); // Yield consistently in both polling modes so idle time can be measured.
}
