/*
 * LAB 40 - Web dashboard cảm biến: JSON API + biểu đồ canvas (không cần thư viện JS ngoài)
 * DHT22 GPIO14 | LDR AO GPIO2 | Biến trở GPIO1 | LCD1602
 * GET /api/sensors -> {"temp":..,"hum":..,"lux":..,"pot":..,"uptime":..}
 * GET /api/history -> 60 mẫu gần nhất (lưu trong RAM, mỗi 2 s)
 */
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ArduinoJson.h>
#include <math.h>

#define DHT_PIN 14
#define LDR_PIN 2
#define POT_PIN 1
DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);
WebServer server(80);

struct Sample { float temp, hum, lux; int pot; };
const int HIST = 60;
Sample hist[HIST]; int histHead = 0, histCount = 0;
Sample cur = {NAN, NAN, 0, 0};

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="vi"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Lab 40 - Sensor Dashboard</title>
<style>
body{font-family:sans-serif;max-width:720px;margin:16px auto;padding:0 12px;background:#f6f7f9;color:#222}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px}
.card{background:#fff;border-radius:12px;padding:14px;box-shadow:0 1px 4px rgba(0,0,0,.08)}
.v{font-size:1.8rem;font-weight:bold}.u{color:#666;font-size:.85rem}
canvas{width:100%;height:220px;background:#fff;border-radius:12px;margin-top:12px}
select{padding:6px;border-radius:8px}
</style></head><body>
<h2>ESP32-S3 Sensor Dashboard</h2>
<div class="grid">
 <div class="card"><div class="u">Nhiệt độ</div><div class="v" id="temp">--</div><div class="u">°C</div></div>
 <div class="card"><div class="u">Độ ẩm</div><div class="v" id="hum">--</div><div class="u">%RH</div></div>
 <div class="card"><div class="u">Ánh sáng</div><div class="v" id="lux">--</div><div class="u">lux</div></div>
 <div class="card"><div class="u">Biến trở</div><div class="v" id="pot">--</div><div class="u">ADC (0-4095)</div></div>
</div>
<p>Biểu đồ: <select id="key" onchange="draw()"><option value="temp">Nhiệt độ</option><option value="hum">Độ ẩm</option><option value="lux">Ánh sáng</option><option value="pot">Biến trở</option></select>
<span class="u" id="up"></span></p>
<canvas id="c" width="700" height="220"></canvas>
<script>
let H=[];
function draw(){const k=document.getElementById('key').value,c=document.getElementById('c'),x=c.getContext('2d');
 x.clearRect(0,0,c.width,c.height);const v=H.map(s=>s[k]).filter(a=>a!==null);if(v.length<2)return;
 let mn=Math.min(...v),mx=Math.max(...v);if(mx-mn<1e-6){mx+=1;mn-=1;}
 const px=i=>40+i*(c.width-50)/(H.length-1),py=a=>c.height-20-(a-mn)*(c.height-40)/(mx-mn);
 x.strokeStyle='#ddd';x.fillStyle='#666';x.font='11px sans-serif';
 for(let i=0;i<=4;i++){const a=mn+(mx-mn)*i/4,y=py(a);x.beginPath();x.moveTo(40,y);x.lineTo(c.width-10,y);x.stroke();x.fillText(a.toFixed(1),2,y+4);}
 x.strokeStyle='#2563eb';x.lineWidth=2;x.beginPath();H.forEach((s,i)=>{const y=py(s[k]);i?x.lineTo(px(i),y):x.moveTo(px(i),y);});x.stroke();}
function poll(){fetch('/api/sensors').then(r=>r.json()).then(d=>{
 for(const k of ['temp','hum','lux','pot'])document.getElementById(k).innerText=d[k]===null?'--':(k==='pot'?d[k]:d[k].toFixed(1));
 document.getElementById('up').innerText='uptime '+d.uptime+' s';});}
function hist(){fetch('/api/history').then(r=>r.json()).then(d=>{H=d;draw();});}
poll();hist();setInterval(poll,2000);setInterval(hist,4000);
</script></body></html>
)rawliteral";

float readLux() {
  float v = analogRead(LDR_PIN) / 4095.0 * 3.3; if (v > 3.29) v = 3.29;
  float r = 2000 * v / (1 - v / 3.3);
  return pow(50e3 * pow(10, 0.7) / r, 1 / 0.7);
}

void addSample(JsonObject o, const Sample& s) {
  if (isnan(s.temp)) o["temp"] = nullptr; else o["temp"] = round(s.temp * 10) / 10.0;
  if (isnan(s.hum)) o["hum"] = nullptr; else o["hum"] = round(s.hum * 10) / 10.0;
  o["lux"] = round(s.lux * 10) / 10.0;
  o["pot"] = s.pot;
}

void handleSensors() {
  JsonDocument doc;
  addSample(doc.to<JsonObject>(), cur);
  doc["uptime"] = millis() / 1000;
  String out; serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleHistory() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < histCount; i++) addSample(arr.add<JsonObject>(), hist[(histHead - histCount + i + HIST) % HIST]);
  String out; serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  Wire.begin(41, 40); lcd.init(); lcd.backlight(); lcd.print("Ket noi WiFi...");
  WiFi.begin("Wokwi-GUEST", "");
  while (WiFi.status() != WL_CONNECTED) delay(300);
  lcd.clear(); lcd.print(WiFi.localIP());
  Serial.printf("Dashboard: http://localhost:8180  (IP mo phong %s)\n", WiFi.localIP().toString().c_str());
  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/sensors", handleSensors);
  server.on("/api/history", handleHistory);
  server.begin();
}

void loop() {
  server.handleClient();
  static unsigned long t = 0;
  if (millis() - t >= 2000) {
    t = millis();
    float h = dht.readHumidity(), c = dht.readTemperature();
    if (!isnan(c)) { cur.temp = c; cur.hum = h; }
    cur.lux = readLux(); cur.pot = analogRead(POT_PIN);
    hist[histHead] = cur; histHead = (histHead + 1) % HIST; if (histCount < HIST) histCount++;
    lcd.setCursor(0, 1); lcd.printf("%.1fC %.0f%% %4.0flx", cur.temp, cur.hum, cur.lux);
  }
}
