/*
 * LAB 21 - Bai mo rong 3: Dashboard web: lux, PWM, che do va do thi truc tiep.
 * LDR2 | LED17 | MODE4 | LCD SDA41/SCL40.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <esp_arduino_version.h>
#include <math.h>

constexpr uint8_t LDR_PIN = 2, LED_PIN = 17, BTN_PIN = 4, PWM_CH = 0;
constexpr uint32_t SAMPLE_MS = 300;
constexpr float GAMMA = 0.7f, RL10 = 50.0f;
enum class LampMode : uint8_t { AUTO, ON, OFF };
LampMode mode = LampMode::AUTO;
LiquidCrystal_I2C lcd(0x27, 16, 2);
float lux = NAN;
int duty = 0;
bool pwmReady = false, adcSaturated = false;
bool lastButton = HIGH, stableButton = HIGH;
uint32_t buttonChanged = 0, lastSample = 0;

const char* modeName() {
  return mode == LampMode::AUTO ? "AUTO" : mode == LampMode::ON ? "ON" : "OFF";
}

// Cau phan ap module Wokwi: LDR noi tiep R co dinh 10k.
// Dung ti so ADC de quy doi dung khi cap 3.3 V, ADC 12 bit.
float adcToLux(float a) {
  if (!isfinite(a) || a < 0 || a > 4095) return NAN;
  if (a < 1) a = 1;
  if (a > 4094) a = 4094;
  float r = 10000.0f * a / (4095.0f - a);
  return powf(RL10 * 1000.0f * powf(10.0f, GAMMA) / r, 1.0f / GAMMA);
}

float readLux() {
  int a = analogRead(LDR_PIN);
  adcSaturated = a == 0 || a == 4095;
  return adcToLux(a);
}

int logDuty(float value) {
  if (!isfinite(value) || value < 0) return 0;
  if (value <= 10) return 255;
  if (value >= 500) return 0;
  return int(lroundf(255.0f * (1.0f - log10f(value / 10.0f) / log10f(50.0f))));
}

void writeDuty(int value) {
  if (value < 0) value = 0;
  if (value > 255) value = 255;
  duty = pwmReady ? value : 0;
  if (!pwmReady) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LED_PIN, duty);
#else
  ledcWrite(PWM_CH, duty);
#endif
}

bool modePressed(uint32_t now) {
  bool raw = digitalRead(BTN_PIN);
  if (raw != lastButton) { lastButton = raw; buttonChanged = now; }
  if (raw != stableButton && uint32_t(now - buttonChanged) >= 40) {
    stableButton = raw;
    if (stableButton == LOW) {
      mode = LampMode((uint8_t(mode) + 1) % 3);
      Serial.printf("MODE=%s\n", modeName()); return true;
    }
  }
  return false;
}

void printLine(uint8_t row, const char* text) {
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16; i++) lcd.print(' ');
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < 16 && text[i]; i++) lcd.print(text[i]);
}

void showLux() {
  char line[40];
  if (!isfinite(lux)) snprintf(line, sizeof(line), "Lux: N/A    %-4s", modeName());
  else if (lux < 10000) snprintf(line, sizeof(line), "Lux:%8.1f%-4s", lux, modeName());
  else if (lux < 1000000) snprintf(line, sizeof(line), "Lux:%7.1fk%-4s", lux / 1000, modeName());
  else snprintf(line, sizeof(line), "Lux:%7.2fM%-4s", lux / 1000000, modeName());
  printLine(0, line);
}

void initHardware() {
  Serial.begin(115200); analogReadResolution(12);
  pinMode(BTN_PIN, INPUT_PULLUP); pinMode(LED_PIN, OUTPUT); digitalWrite(LED_PIN, LOW);
  lastButton = stableButton = digitalRead(BTN_PIN); buttonChanged = millis();
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  pwmReady = ledcAttachChannel(LED_PIN, 5000, 8, PWM_CH);
#else
  pwmReady = ledcSetup(PWM_CH, 5000, 8) > 0;
  if (pwmReady) ledcAttachPin(LED_PIN, PWM_CH);
#endif
  writeDuty(0);
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  printLine(0, "LAB21: LDR LIGHT"); printLine(1, pwmReady ? "Dang cho mau..." : "LOI PWM LED!");
  if (!pwmReady) Serial.println("LOI: khong khoi tao duoc PWM LED.");
  lastSample = millis();
}

#include <WiFi.h>
#include <WebServer.h>
WebServer server(80);
bool webStarted = false, wifiWasConnected = false;
uint32_t lastWifiAttempt = 0;
const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="vi"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Lab 21 - Dashboard ánh sáng</title>
<style>*{box-sizing:border-box}body{margin:0;background:#f3f5f8;color:#172236;font:16px system-ui,sans-serif}main{max-width:960px;margin:48px auto;padding:0 20px}h1{font-size:clamp(25px,4vw,36px);margin:8px 0}p{color:#5b6676;line-height:1.6}.tag{font-size:13px;letter-spacing:2px;color:#976100}.cards{display:grid;grid-template-columns:repeat(3,1fr);gap:16px;margin:28px 0}.card,.chart{background:white;border-radius:16px;padding:24px;box-shadow:0 5px 25px #17223608}.label{font-size:14px;color:#697586}.value{font-size:36px;font-weight:650;margin-top:10px;font-variant-numeric:tabular-nums}.unit{font-size:16px;color:#697586}.status{padding:12px 16px;border-radius:10px;background:#e8eef6}.chart h2{font-size:18px;margin:0 0 16px}canvas{display:block;width:100%;height:240px}.foot{font-size:13px}@media(max-width:620px){main{margin-top:24px}.cards{grid-template-columns:1fr}.value{font-size:30px}}</style>
<main><div class="tag">ESP32-S3 · LAB 21</div><h1>Đèn đường tự động</h1><p>Theo dõi độ rọi và độ sáng đèn. Nhấn MODE trên mô hình để chuyển AUTO / ON / OFF.</p><div class="status" id="status" role="status">Đang kết nối thiết bị…</div>
<div class="cards"><section class="card"><div class="label">Độ rọi</div><div class="value"><span id="lux">—</span> <span class="unit">lux</span></div></section><section class="card"><div class="label">Độ sáng đèn</div><div class="value" id="duty">—</div></section><section class="card"><div class="label">Chế độ</div><div class="value" id="mode">—</div></section></div>
<section class="chart"><h2>Độ rọi · 60 lần cập nhật gần nhất</h2><canvas id="chart" role="img" aria-label="Đồ thị độ rọi đo từ LDR"></canvas><p class="foot" id="updated">Chưa nhận dữ liệu</p></section><p class="foot">Dữ liệu lấy từ ESP32 khoảng mỗi giây; đồ thị bắt đầu trống và không tạo số liệu mẫu.</p></main>
<script>
const $=id=>document.getElementById(id), points=[];let previousSample=null,previousUptime=null;
function draw(){const c=$('chart'),ratio=window.devicePixelRatio||1,w=c.clientWidth,h=240;c.width=w*ratio;c.height=h*ratio;const g=c.getContext('2d');g.setTransform(ratio,0,0,ratio,0,0);g.clearRect(0,0,w,h);const left=62,right=w-12,top=14,bottom=h-30,max=Math.max(1,...points);g.font='12px system-ui';g.fillStyle='#697586';g.strokeStyle='#e6eaf0';for(let i=0;i<4;i++){const y=top+(bottom-top)*i/3;g.beginPath();g.moveTo(left,y);g.lineTo(right,y);g.stroke();g.fillText((max*(1-i/3)).toLocaleString('vi-VN',{maximumFractionDigits:1}),4,y+4)}if(!points.length){g.fillText('Chờ số đo từ thiết bị',left+12,(top+bottom)/2);return}g.strokeStyle='#b97700';g.lineWidth=2;g.beginPath();points.forEach((v,i)=>{const x=left+(right-left)*i/Math.max(1,points.length-1),y=bottom-(bottom-top)*v/max;i?g.lineTo(x,y):g.moveTo(x,y)});g.stroke();if(points.length===1){g.beginPath();g.arc(left,bottom-(bottom-top)*points[0]/max,3,0,2*Math.PI);g.fillStyle='#b97700';g.fill()}g.fillStyle='#697586';g.fillText('Cũ hơn',left,h-6);g.fillText('Mới nhất',right-48,h-6)}
async function refresh(){const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),5000);try{const r=await fetch('/api/data',{cache:'no-store',signal:controller.signal});if(!r.ok)throw Error('HTTP');const d=await r.json();$('mode').textContent=d.mode;$('duty').textContent=d.percent+'%';$('lux').textContent=d.sensor_ok?d.lux.toLocaleString('vi-VN',{maximumFractionDigits:1}):'N/A';$('status').textContent=!d.pwm_ok?'Lỗi khởi tạo PWM đèn':!d.sensor_ok?'Chưa có số đo hợp lệ':d.saturated?'Đã kết nối · ADC chạm biên, lux là giá trị giới hạn':'Đã kết nối thiết bị';if(previousUptime!==null&&d.uptime_ms<previousUptime){points.length=0;previousSample=null}previousUptime=d.uptime_ms;if(d.sensor_ok&&Number.isFinite(d.lux)&&d.sample_ms!==previousSample){points.push(d.lux);if(points.length>60)points.shift();previousSample=d.sample_ms}$('updated').textContent='Nhận dữ liệu lúc '+new Date().toLocaleTimeString('vi-VN');draw()}catch(e){$('status').textContent='Mất kết nối thiết bị · đang thử lại';$('updated').textContent='Dữ liệu đang hiển thị là lần nhận trước';}finally{clearTimeout(timeout);setTimeout(refresh,1000)}}
window.addEventListener('resize',draw);draw();refresh();
</script></html>)HTML";

void applyControl() {
  int target = mode == LampMode::ON ? 255 : mode == LampMode::OFF ? 0 : logDuty(lux);
  writeDuty(target);
}

void draw() {
  showLux(); char line[32];
  if (!pwmReady) snprintf(line, sizeof(line), "LOI PWM LED!");
  else snprintf(line, sizeof(line), "Den:%3d%% WiFi:%s", duty * 100 / 255, WiFi.status() == WL_CONNECTED ? "OK" : "--");
  printLine(1, line);
}

void sendData() {
  char value[32], body[320];
  bool valid = isfinite(lux) && lux >= 0;
  if (valid) snprintf(value, sizeof(value), "%.3f", lux); else snprintf(value, sizeof(value), "null");
  snprintf(body, sizeof(body), "{\"lux\":%s,\"duty\":%d,\"percent\":%d,\"mode\":\"%s\",\"sensor_ok\":%s,\"pwm_ok\":%s,\"saturated\":%s,\"sample_ms\":%lu,\"uptime_ms\":%lu}", value, duty, duty * 100 / 255, modeName(), valid ? "true" : "false", pwmReady ? "true" : "false", adcSaturated ? "true" : "false", (unsigned long)lastSample, (unsigned long)millis());
  server.sendHeader("Cache-Control", "no-store"); server.send(200, "application/json; charset=utf-8", body);
}

void updateNetwork(uint32_t now) {
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wifiWasConnected) {
    // Khong goi server.begin() truoc khi giao dien mang san sang.
    if (!webStarted) { server.begin(); webStarted = true; }
    Serial.printf("WiFi IP: %s | Dashboard: http://localhost:8180/\n", WiFi.localIP().toString().c_str()); draw();
  }
  if (!connected && wifiWasConnected) { Serial.println("Mat WiFi, den van hoat dong."); draw(); }
  if (!connected && uint32_t(now - lastWifiAttempt) >= 15000) { lastWifiAttempt = now; WiFi.reconnect(); }
  wifiWasConnected = connected;
  if (connected && webStarted) server.handleClient();
}

void setup() {
  initHardware();
  server.on("/", HTTP_GET, [](){ server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/api/data", HTTP_GET, sendData);
  server.onNotFound([](){ server.send(404, "text/plain; charset=utf-8", "Not found"); });
  WiFi.mode(WIFI_STA); WiFi.begin("Wokwi-GUEST", "", 6); lastWifiAttempt = millis();
  Serial.println("Dang ket noi Wokwi-GUEST. Dashboard tai localhost:8180 khi mang san sang.");
}

void loop() {
  uint32_t now = millis();
  if (modePressed(now)) { applyControl(); draw(); }
  if (uint32_t(now - lastSample) >= SAMPLE_MS) {
    lastSample = now; lux = readLux(); applyControl(); draw();
    Serial.printf("lux=%.2f duty=%d mode=%s%s\n", lux, duty, modeName(), adcSaturated ? " [ADC cham bien]" : "");
  }
  updateNetwork(now);
}
