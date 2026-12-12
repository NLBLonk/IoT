/*
 * LAB 48 - CAPSTONE NHÀ THÔNG MINH: cảm biến + tự động hoá + Web/WebSocket (LAN) + MQTT (cloud)
 * Cảm biến : DHT22 GPIO14 | LDR GPIO2 | MQ-2 AOUT GPIO9 | PIR GPIO13
 * Chấp hành: Đèn LED PWM GPIO17 | Quạt = relay GPIO39 | Cửa = servo GPIO38 | Còi GPIO18
 * Nút GPIO4: chuyển AUTO/MANUAL | LCD1602
 * Một định dạng lệnh JSON dùng chung cho WebSocket và MQTT:
 *   {"mode":"auto"|"manual","light":0..255,"fan":0|1,"door":0|1,"tempMax":30,"luxMin":50}
 * MQTT: dlu/iot/<ID>/home/state (retained), dlu/iot/<ID>/home/cmd, dlu/iot/<ID>/home/status (LWT)
 */
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <PubSubClient.h>
#include <Preferences.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <math.h>

#define STUDENT_ID "2312678"

#ifndef LAB48_SCHEDULE
#define LAB48_SCHEDULE 0
#endif
#ifndef LAB48_KEYPAD
#define LAB48_KEYPAD 0
#endif
#if LAB48_SCHEDULE
#include <time.h>
#endif
#define DHT_PIN 14
#define LDR_PIN 2
#define GAS_PIN 9
#define PIR_PIN 13
#define LIGHT_PIN 17
#define FAN_PIN 39
#define DOOR_PIN 38
#define BUZZER 18
#define BTN_PIN 4
const String BASE = String("dlu/iot/") + STUDENT_ID + "/home";

WebServer server(80);
WebSocketsServer ws(81);
WiFiClient net; PubSubClient mqtt(net);
Preferences prefs;
DHT dht(DHT_PIN, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);

struct Home {
  float temp = NAN, hum = NAN, lux = 0; int gas = 0; bool motion = false;
  bool autoMode = true; int light = 0; bool fan = false, door = false, gasAlarm = false;
  float tempMax = 30; float luxMin = 50;
  unsigned long lastMotion = 0;
  // Desired manual states: safety override must never erase these requests.
  int manualLight = 0;
  bool manualFan = false, manualDoor = false;
} H;
int gasBaseline = 0;
int gasTrip = 0;
int gasReset = 0;
bool stateDirty = true;
// Chỉ để kiểm thử NVS trên Wokwi; xóa endpoint sau khi xác nhận.
unsigned long nvsTestRebootAt = 0;

#if LAB48_SCHEDULE
struct DailySchedule {
  bool enabled = true;
  int lightOn = 18 * 60, lightOff = 23 * 60;
  int fanOn = 12 * 60, fanOff = 13 * 60;
} SCH;
bool ntpReady = false;
int currentMinute = -1;
#endif

#if LAB48_KEYPAD
// Demo pin only; do not use this hard-coded code for real door security.
const char ACCESS_CODE[] = "1234";
const uint8_t keypadRows[4] = {5, 6, 7, 8};
const uint8_t keypadCols[4] = {10, 11, 12, 15};
const char KEYS[4][4] = {
  {'1','2','3','A'}, {'4','5','6','B'},
  {'7','8','9','C'}, {'*','0','#','D'}
};
String pinBuffer;
bool keypadUnlocked = false;
unsigned long unlockedUntil = 0;
#endif

// ------------------------------------------------------------------ giao diện web
const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="vi"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Smart Home DLU</title>
<style>
body{font-family:sans-serif;max-width:640px;margin:14px auto;padding:0 12px;background:#f3f4f6;color:#111}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:10px}
.card{background:#fff;border-radius:12px;padding:12px;box-shadow:0 1px 3px rgba(0,0,0,.08)}
.v{font-size:1.5rem;font-weight:bold}.u{color:#6b7280;font-size:.8rem}
button{padding:9px 14px;border:none;border-radius:8px;color:#fff;background:#6b7280;cursor:pointer;margin:3px}
button.on{background:#16a34a}.alarm{background:#dc2626!important;color:#fff}
input[type=range]{width:100%}
</style></head><body>
<h2>🏠 Smart Home DLU <small id="conn" class="u">...</small></h2>
<div class="grid">
 <div class="card"><div class="u">Nhiệt độ</div><div class="v" id="temp">--</div></div>
 <div class="card"><div class="u">Độ ẩm</div><div class="v" id="hum">--</div></div>
 <div class="card"><div class="u">Ánh sáng</div><div class="v" id="lux">--</div></div>
 <div class="card" id="gascard"><div class="u">Khí gas (ADC)</div><div class="v" id="gas">--</div></div>
 <div class="card"><div class="u">Chuyển động</div><div class="v" id="motion">--</div></div>
</div>
<div class="card" style="margin-top:10px">
 <button id="mode" onclick="send({mode:S.autoMode?'manual':'auto'})">AUTO</button>
 <button id="fan" onclick="send({fan:S.fan?0:1})">Quạt</button>
 <button id="door" onclick="send({door:S.door?0:1})">Cửa</button>
 <div class="u" style="margin-top:8px">Đèn: <b id="lv">0</b></div>
 <input type="range" min="0" max="255" id="light" onchange="send({light:+this.value})">
 <div class="u">Ngưỡng quạt (°C): <input type="number" id="tmax" step="0.5" style="width:70px" onchange="send({tempMax:+this.value})">
  Ngưỡng đèn (lux): <input type="number" id="lmin" style="width:70px" onchange="send({luxMin:+this.value})"></div>
</div>
<div class="card alarm" id="gasWarn" style="display:none"><b>CẢNH BÁO GAS!</b> Đã bật quạt, mở cửa và kích hoạt còi; không thể tắt bằng MANUAL.</div>
<div class="card" id="scheduleBox" style="display:none">
 <b>Lịch NTP (áp dụng khi AUTO)</b>
 <p><label><input type="checkbox" id="schedOn"> Bật lịch</label></p>
 <p>Đèn: <input id="lightOn" type="time" value="18:00"> – <input id="lightOff" type="time" value="23:00"></p>
 <p>Quạt: <input id="fanOn" type="time" value="12:00"> – <input id="fanOff" type="time" value="13:00"></p>
 <button onclick="saveSchedule()">Lưu lịch</button><span id="ntpText"></span>
</div>
<div class="card" id="keypadBox" style="display:none">Khóa keypad: <b id="keypadText">ĐANG KHÓA</b>. Nhập 1234# trên keypad mô phỏng; gas luôn mở cửa.</div>
<script>
const wsPort = location.port === '8180' ? 8181 : 81; let sock, S = {};
function set(id,on,txt){const b=document.getElementById(id);b.className=on?'on':'';if(txt)b.innerText=txt;}
function render(d){S=d;temp.innerText=d.temp+'°C';hum.innerText=d.hum+'%';lux.innerText=d.lux;gas.innerText=d.gas;
 motion.innerText=d.motion?'CÓ':'không';gascard.className='card'+(d.gasAlarm?' alarm':'');gasWarn.style.display=d.gasAlarm?'block':'none';
 set('mode',d.autoMode,d.autoMode?'Chế độ: AUTO':'Chế độ: MANUAL');set('fan',d.fan,'Quạt '+(d.fan?'BẬT':'TẮT'));
 set('door',d.door,'Cửa '+(d.door?'MỞ':'ĐÓNG'));lv.innerText=d.light;
 for(const [id,k] of [['light','light'],['tmax','tempMax'],['lmin','luxMin']]){const e=document.getElementById(id);if(document.activeElement!==e)e.value=d[k];}
 scheduleBox.style.display=d.schedule?'block':'none';
 if(d.schedule){schedOn.checked=d.schedule.enabled;ntpText.innerText=d.schedule.ntpReady?' (NTP OK)':' (đang đợi NTP)';
  for(const k of ['lightOn','lightOff','fanOn','fanOff']){const e=document.getElementById(k);if(document.activeElement!==e)e.value=d.schedule[k];}}
 keypadBox.style.display=typeof d.keypadUnlocked==='boolean'?'block':'none';
 if(typeof d.keypadUnlocked==='boolean')keypadText.innerText=d.keypadUnlocked?'ĐÃ MỞ':'ĐANG KHÓA';}
function connect(){sock=new WebSocket(`ws://${location.hostname}:${wsPort}/`);
 sock.onopen=()=>conn.innerText='● online';sock.onclose=()=>{conn.innerText='○ offline';setTimeout(connect,2000);};
 sock.onmessage=e=>render(JSON.parse(e.data));}
function send(o){if(sock&&sock.readyState===1)sock.send(JSON.stringify(o));}
function saveSchedule(){const o={enabled:schedOn.checked};for(const k of ['lightOn','lightOff','fanOn','fanOff'])o[k]=document.getElementById(k).value;
 send({schedule:o});}
connect();
</script></body></html>
)rawliteral";

// ------------------------------------------------------------------ tiện ích
float readLux() {
  float v = constrain(analogRead(LDR_PIN) / 4095.0f * 3.3f, 0.01f, 3.29f);
  float r = 2000 * v / (1 - v / 3.3);
  return pow(50e3 * pow(10, 0.7) / r, 1 / 0.7);
}
// ESP32-S3: 14-bit PWM max. Servo uses an independent LEDC timer (channel 2).
// 50Hz = 20,000us per period; 14-bit max duty is 16,383.
void servoDoor(bool open) {
  const uint32_t pulseUs = (uint32_t)map(open ? 90 : 0, 0, 180, 500, 2400);
  const uint32_t duty = pulseUs * 16383UL / 20000UL;
  ledcWrite(2, duty);
}

String stateJson() {
  JsonDocument d;
  d["temp"] = isnan(H.temp) ? 0 : round(H.temp * 10) / 10.0; d["hum"] = isnan(H.hum) ? 0 : round(H.hum);
  d["lux"] = round(H.lux); d["gas"] = H.gas; d["motion"] = H.motion; d["gasAlarm"] = H.gasAlarm;
  d["autoMode"] = H.autoMode; d["light"] = H.light; d["fan"] = H.fan; d["door"] = H.door;
  d["tempMax"] = H.tempMax; d["luxMin"] = H.luxMin;
  d["gasTrip"] = gasTrip;
#if LAB48_SCHEDULE
  JsonObject sc = d["schedule"].to<JsonObject>();
  sc["enabled"] = SCH.enabled;
  sc["ntpReady"] = ntpReady;
  auto hm = [](int t) { char b[6]; snprintf(b,sizeof(b),"%02d:%02d",t/60,t%60); return String(b); };
  sc["lightOn"] = hm(SCH.lightOn); sc["lightOff"] = hm(SCH.lightOff);
  sc["fanOn"] = hm(SCH.fanOn); sc["fanOff"] = hm(SCH.fanOff);
#endif
#if LAB48_KEYPAD
  d["keypadUnlocked"] = keypadUnlocked;
#endif
  String s; serializeJson(d, s); return s;
}

// Change AUTO/MANUAL without losing last actual output levels.
void setAutoMode(bool enable) {
  if (!enable && H.autoMode) {
    H.manualLight = H.light;
    H.manualFan = H.fan && !H.gasAlarm;
    H.manualDoor = H.door && !H.gasAlarm;
  }
  if (enable != H.autoMode) {
    H.autoMode = enable;
    Serial.printf("Che do: %s\r\n", enable ? "AUTO" : "MANUAL");
    stateDirty = true;
  }
}

#if LAB48_SCHEDULE
bool parseHM(const char* v, int& out) {
  if (!v || strlen(v) != 5 || v[2] != ':' || v[0] < '0' || v[0] > '9' || v[1] < '0' || v[1] > '9' || v[3] < '0' || v[3] > '9' || v[4] < '0' || v[4] > '9') return false;
  int hh=(v[0]-'0')*10+v[1]-'0', mm=(v[3]-'0')*10+v[4]-'0';
  if(hh>23 || mm>59) return false;
  out = hh*60+mm; return true;
}
bool inInterval(int m, int start, int stop) {
  if(start==stop || m<0) return false;
  return start<stop ? (m>=start && m<stop) : (m>=start || m<stop);
}
void updateNtp() {
  static unsigned long lastCheck = 0;
  if(millis()-lastCheck<1000) return;
  lastCheck=millis();
  time_t now = time(nullptr);
  bool valid = now >= 1700000000;
  if(valid) {
    struct tm t; localtime_r(&now,&t);
    currentMinute=t.tm_hour*60+t.tm_min;
    static int lastPrinted=-1;
    if(lastPrinted != currentMinute) {
      lastPrinted=currentMinute;
      Serial.printf("NTP %02d:%02d:%02d (+07)\r\n",t.tm_hour,t.tm_min,t.tm_sec);
    }
  }
  if(ntpReady!=valid) { ntpReady=valid; stateDirty=true; }
}
#endif

#if LAB48_KEYPAD
char scanKeypad() {
  for(int r=0;r<4;r++) {
    digitalWrite(keypadRows[r], LOW);
    delayMicroseconds(5);
    for(int c=0;c<4;c++) {
      if(digitalRead(keypadCols[c]) == LOW) {
        digitalWrite(keypadRows[r], HIGH);
        return KEYS[r][c];
      }
    }
    digitalWrite(keypadRows[r], HIGH);
  }
  return 0;
}
void checkKeypad() {
  static char prev=0;
  static unsigned long lastTransition=0;
  static char accepted=0;
  char k=scanKeypad();
  if(k!=prev) { prev=k; lastTransition=millis(); }
  if(millis()-lastTransition>=50 && k!=accepted) {
    accepted=k;
    if(k=='*') { pinBuffer=""; Serial.println("KEYPAD: xoa ma"); }
    else if(k=='#') {
      if(pinBuffer==ACCESS_CODE) {
        keypadUnlocked=true; unlockedUntil=millis()+10000;
        H.manualDoor=true; stateDirty=true;
        Serial.println("KEYPAD: PIN OK, mo cua 10s");
      } else Serial.println("KEYPAD: sai PIN");
      pinBuffer="";
    } else if(k>='0' && k<='9') {
      if(pinBuffer.length()>=4) pinBuffer="";
      pinBuffer+=k;
      Serial.println("KEYPAD: *");
    }
  }
  if(keypadUnlocked && (int32_t)(millis()-unlockedUntil)>=0) {
    keypadUnlocked=false; H.manualDoor=false; stateDirty=true;
    Serial.println("KEYPAD: khoa lai");
  }
}
#endif

void automate();
void drive();

// Xử lý lệnh chung cho cả WebSocket lẫn MQTT
void handleCommand(const uint8_t* payload, size_t len, const char* src) {
  JsonDocument d;
  if (deserializeJson(d, payload, len)) return;
  Serial.printf("[%s] %.*s\n", src, (int)len, (const char*)payload);
  if (d["mode"].is<const char*>()) {
    String mode = d["mode"].as<const char*>();
    if(mode=="auto") setAutoMode(true);
    else if(mode=="manual") setAutoMode(false);
  }
  if (!d["light"].isNull()) { setAutoMode(false); H.manualLight = constrain(d["light"].as<int>(), 0, 255); }
  if (!d["fan"].isNull()) { setAutoMode(false); H.manualFan = d["fan"].as<int>() != 0; }
  if (!d["door"].isNull()) {
    bool open=d["door"].as<int>()!=0;
#if LAB48_KEYPAD
    if(open && !keypadUnlocked) Serial.println("KEYPAD: cua khoa, tu choi lenh mo");
    else H.manualDoor=open;
#else
    H.manualDoor=open;
#endif
  }
  bool saveCfg = false;
  if (!d["tempMax"].isNull()) { H.tempMax = constrain(d["tempMax"].as<float>(), 15.0f, 45.0f); saveCfg = true; }
  if (!d["luxMin"].isNull())  { H.luxMin = constrain(d["luxMin"].as<float>(), 1.0f, 2000.0f); saveCfg = true; }
  if (saveCfg) {
    if (prefs.begin("home", false)) {
      const size_t a = prefs.putFloat("tmax", H.tempMax);
      const size_t b = prefs.putFloat("lmin", H.luxMin);
      prefs.end();
      Serial.printf("[NVS] SAVE: tmax=%.1f lmin=%.1f | bytes=%u/%u\n",
                    H.tempMax, H.luxMin, (unsigned)a, (unsigned)b);
    } else {
      Serial.println("[NVS] LOI: khong mo duoc namespace home de ghi");
    }
  }
#if LAB48_SCHEDULE
  if(d["schedule"].is<JsonObject>()) {
    JsonObject sch=d["schedule"].as<JsonObject>();
    if(!sch["enabled"].isNull()) SCH.enabled=sch["enabled"].as<bool>();
    if(sch["lightOn"].is<const char*>()) parseHM(sch["lightOn"].as<const char*>(),SCH.lightOn);
    if(sch["lightOff"].is<const char*>()) parseHM(sch["lightOff"].as<const char*>(),SCH.lightOff);
    if(sch["fanOn"].is<const char*>()) parseHM(sch["fanOn"].as<const char*>(),SCH.fanOn);
    if(sch["fanOff"].is<const char*>()) parseHM(sch["fanOff"].as<const char*>(),SCH.fanOff);
    prefs.begin("home",false);
    prefs.putBool("sen",SCH.enabled);
    prefs.putInt("lon",SCH.lightOn); prefs.putInt("lof",SCH.lightOff);
    prefs.putInt("fon",SCH.fanOn); prefs.putInt("fof",SCH.fanOff);
    prefs.end();
    Serial.println("Da luu lich NTP vao NVS");
  }
#endif
  automate();
  drive();
  stateDirty = true;
}

void onWs(uint8_t num, WStype_t type, uint8_t* payload, size_t len) {
  if (type == WStype_CONNECTED) { String s = stateJson(); ws.sendTXT(num, s); }
  else if (type == WStype_TEXT) handleCommand(payload, len, "WS");
}
void onMqtt(char* topic, byte* payload, unsigned int len) { handleCommand(payload, len, "MQTT"); }

void ensureMqtt() {
  static unsigned long lastTry = 0;
  if (WiFi.status()!=WL_CONNECTED || mqtt.connected() || millis() - lastTry < 5000) return;
  lastTry = millis();
  String id = String("esp32-home-") + STUDENT_ID + "-" + String((uint32_t)esp_random(), HEX);
  if (mqtt.connect(id.c_str(), nullptr, nullptr, (BASE + "/status").c_str(), 1, true, "offline")) {
    mqtt.publish((BASE + "/status").c_str(), "online", true);
    mqtt.subscribe((BASE + "/cmd").c_str());
    stateDirty = true;
  }
}

// ------------------------------------------------------------------ logic tự động hoá
void readSensors() {
  static unsigned long tDht = 0;
  if (millis() - tDht > 2000) { tDht = millis(); float c = dht.readTemperature(), h = dht.readHumidity(); if (!isnan(c)) { H.temp = c; H.hum = h; } }
  H.lux = readLux();
  H.gas = analogRead(GAS_PIN);
  bool m = digitalRead(PIR_PIN);
  if (m) H.lastMotion = millis();
  if (m != H.motion) { H.motion = m; stateDirty = true; }
  // Hysteresis avoids flicker and keeps threshold reachable within 12-bit ADC.
  bool ga = H.gasAlarm ? (H.gas >= gasReset) : (H.gas >= gasTrip);
  if (ga != H.gasAlarm) {
    H.gasAlarm=ga; stateDirty=true;
    Serial.printf("GAS %s: ADC=%d (trip=%d reset=%d)\r\n",ga?"CANH BAO":"AN TOAN",H.gas,gasTrip,gasReset);
  }
}

void automate() {
  bool recentMotion = H.lastMotion && millis()-H.lastMotion<30000;
  int light = H.autoMode ? ((H.lux<H.luxMin && recentMotion) ? 255 : 0) : H.manualLight;
  bool fan = H.autoMode ? (!isnan(H.temp) && H.temp>H.tempMax) : H.manualFan;
  bool door = H.manualDoor;
#if LAB48_SCHEDULE
  if(H.autoMode && SCH.enabled && ntpReady) {
    light = (light || inInterval(currentMinute,SCH.lightOn,SCH.lightOff)) ? 255 : 0;
    fan = fan || inInterval(currentMinute,SCH.fanOn,SCH.fanOff);
  }
#endif
  if(H.gasAlarm) { fan=true; door=true; } // GAS OVERRIDE: mode, keypad and schedule cannot disable.
  if(light!=H.light || fan!=H.fan || door!=H.door) {
    H.light=light; H.fan=fan; H.door=door; stateDirty=true;
  }
}

void drive() {
  ledcWrite(0, H.light);
  digitalWrite(FAN_PIN, H.fan);
  servoDoor(H.door);
  // Use channel 4: independent LEDC timer from LED (ch0) and servo (ch2).
  ledcWriteTone(4, H.gasAlarm && ((millis()/200)%2) ? 2500 : 0);
}

// ------------------------------------------------------------------ setup / loop
void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT); pinMode(FAN_PIN, OUTPUT); pinMode(BTN_PIN, INPUT_PULLUP);
  // Use channels 0, 2, 4 (separate timers on ESP32-S3; max resolution 14 bit).
  ledcSetup(0, 5000, 8); ledcAttachPin(LIGHT_PIN, 0);
  ledcSetup(2, 50, 14); ledcAttachPin(DOOR_PIN, 2);
  ledcSetup(4, 2500, 8); ledcAttachPin(BUZZER, 4);
  ledcWriteTone(4, 0);
#if LAB48_KEYPAD
  for(int i=0;i<4;i++){pinMode(keypadRows[i],OUTPUT);digitalWrite(keypadRows[i],HIGH);pinMode(keypadCols[i],INPUT_PULLUP);}
#endif
  dht.begin();
  // NVS: đọc các ngưỡng đã lưu trước khi chạy Web/MQTT.
  if (prefs.begin("home", false)) {
    H.tempMax = constrain(prefs.getFloat("tmax", 30.0f), 15.0f, 45.0f);
    H.luxMin = constrain(prefs.getFloat("lmin", 50.0f), 1.0f, 2000.0f);
    Serial.printf("[NVS] LOAD: tmax=%.1f lmin=%.1f\n", H.tempMax, H.luxMin);
  } else {
    Serial.println("[NVS] LOI: khong mo duoc namespace home de doc");
  }
#if LAB48_SCHEDULE
  SCH.enabled=prefs.getBool("sen",true);
  SCH.lightOn=prefs.getInt("lon",18*60); SCH.lightOff=prefs.getInt("lof",23*60);
  SCH.fanOn=prefs.getInt("fon",12*60); SCH.fanOff=prefs.getInt("fof",13*60);
#endif
  prefs.end();
  Wire.begin(41, 40); lcd.init(); lcd.backlight(); lcd.print("Hieu chuan gas..");
  long s = 0; for (int i = 0; i < 20; i++) { s += analogRead(GAS_PIN); delay(50); }
  gasBaseline = s / 20;
  int rise = gasBaseline/20 > 90 ? gasBaseline/20 : 90;
  gasTrip = gasBaseline+rise > 4095 ? 4095 : gasBaseline+rise;
  int resetRise = gasBaseline/40 > 40 ? gasBaseline/40 : 40;
  gasReset = gasBaseline+resetRise;
  Serial.printf("LAB 48 ID=%s | gas nen=%d | CANH BAO >=%d | RESET <%d\r\n", STUDENT_ID, gasBaseline, gasTrip, gasReset);
  lcd.clear(); lcd.print("Ket noi WiFi...");
  WiFi.begin("Wokwi-GUEST", "");
  unsigned long wifiStart=millis();
  while (WiFi.status()!=WL_CONNECTED && millis()-wifiStart<20000) delay(300);
  Serial.printf("WiFi: %s | IP=%s\r\n", WiFi.status()==WL_CONNECTED?"OK":"CHUA KET NOI",WiFi.localIP().toString().c_str());
#if LAB48_SCHEDULE
  configTime(7*3600,0,"pool.ntp.org","time.google.com");
  Serial.println("NTP: dang dong bo UTC+7");
#endif
  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/state", []() { server.send(200, "application/json", stateJson()); });
  // THỬ NGHIỆM: mở http://localhost:8180/test-restart để gọi ESP.restart().
  // KHÔNG giữ endpoint này trong firmware sử dụng thực tế (thiếu xác thực).
  server.on("/test-restart", HTTP_GET, []() {
    server.send(200, "text/plain; charset=utf-8",
                "Da nhan lenh. ESP32 se ESP.restart() sau 1 giay. Quay lai / va tai lai trang.");
    nvsTestRebootAt = millis() + 1000;
    Serial.println("[NVS TEST] Lenh reboot nhan tu trang web");
  });
  server.begin();
  ws.begin(); ws.onEvent(onWs);
  mqtt.setServer("broker.hivemq.com", 1883); mqtt.setCallback(onMqtt); mqtt.setBufferSize(512);
  lcd.clear(); lcd.print(WiFi.localIP());
}

void loop() {
  server.handleClient(); ws.loop();
  if (nvsTestRebootAt && (int32_t)(millis() - nvsTestRebootAt) >= 0) {
    Serial.println("[NVS TEST] Thuc hien ESP.restart()...");
    Serial.flush();
    delay(50);
    ESP.restart();
  }
  ensureMqtt(); mqtt.loop();

  // Debounce: one toggle per physical press.
  static int rawPrev=HIGH, stable=HIGH; static unsigned long changedAt=0;
  int b=digitalRead(BTN_PIN);
  if(b!=rawPrev){rawPrev=b;changedAt=millis();}
  if(millis()-changedAt>50 && b!=stable){stable=b;if(stable==LOW)setAutoMode(!H.autoMode);}
#if LAB48_SCHEDULE
  updateNtp();
#endif
#if LAB48_KEYPAD
  checkKeypad();
#endif
  static unsigned long wifiRetry=0;
  if(WiFi.status()!=WL_CONNECTED && millis()-wifiRetry>5000){wifiRetry=millis();WiFi.reconnect();}

  static unsigned long ts = 0;
  if (millis() - ts > 200) { ts = millis(); readSensors(); automate(); drive(); }

  // Phát trạng thái: ngay khi có thay đổi, và định kỳ 5 s
  static unsigned long tp = 0;
  if (stateDirty || millis() - tp > 5000) {
    tp = millis(); stateDirty = false;
    String s = stateJson();
    ws.broadcastTXT(s);
    if (mqtt.connected()) mqtt.publish((BASE + "/state").c_str(), s.c_str(), true);
    lcd.setCursor(0, 1);
    lcd.print("                ");
    lcd.setCursor(0,1);
    if(H.gasAlarm) lcd.print("!!! CANH BAO GAS");
    else lcd.printf("%s %.0fC %s%s", H.autoMode?"AUTO":"MAN", isnan(H.temp)?0:H.temp, H.fan?"F":"-",H.door?"D":"-");
  }
}
