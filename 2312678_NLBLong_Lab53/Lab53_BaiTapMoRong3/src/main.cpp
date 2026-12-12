
/*
 * LAB 53 - Điều khiển nhà thông minh bằng NGÔN NGỮ TỰ NHIÊN (Gemini + web chat trên ESP32)
 * Người dùng gõ: "trời tối quá, bật đèn nửa sáng và mở cửa giúp tôi" -> Gemini trả JSON hành động -> ESP32 thực thi.
 * Đèn PWM GPIO17 | Quạt (relay) GPIO39 | Cửa (servo) GPIO38 | Còi GPIO18 | DHT22 GPIO14 | LDR GPIO2 | LCD1602
 * Web: http://localhost:8180   API: POST /api/chat {"message":"..."}
 * Nguyên tắc an toàn: đầu ra của AI là dữ liệu KHÔNG tin cậy -> kiểm tra kiểu, giới hạn phạm vi trước khi thực thi.
 */
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <math.h>
#include "gemini.h"
#include "safety_policy.h"

#define LIGHT_PIN 17
#define FAN_PIN 39
#define DOOR_PIN 38
#define BUZZER 18
#define DHT_PIN 14
#define LDR_PIN 2

WebServer server(80);
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHT_PIN, DHT22);

struct {
  int light = 0;
  bool fan = false, door = false, buzzer = false;
} st;

String history[6];
int histN = 0;     // 3 lượt hội thoại gần nhất (user/model)

const char* SYSTEM_PROMPT = R"(Bạn là bộ điều khiển nhà thông minh chạy trên ESP32. Thiết bị:
- light: đèn, độ sáng 0-255 (0 tắt, 128 nửa sáng, 255 sáng nhất)
- fan: quạt, 0 tắt / 1 bật
- door: cửa, 0 đóng / 1 mở
- buzzer: còi, 0 tắt / 1 bật
Mỗi lần trả lời CHỈ xuất một đối tượng JSON đúng dạng:
{"reply":"câu trả lời tiếng Việt ngắn gọn","actions":{"light":null,"fan":null,"door":null,"buzzer":null}}
Trường nào không cần đổi thì để null. Chỉ đổi thiết bị khi người dùng yêu cầu hoặc khi suy luận hợp lý từ số liệu
(ví dụ người dùng nói "nóng quá" và nhiệt độ cao thì bật quạt). Không bịa thiết bị khác. Nếu yêu cầu không rõ, hỏi lại trong reply.)";

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Lab 53 - AI Home Chat</title>
<style>
body{
  font-family:sans-serif;
  max-width:560px;
  margin:0 auto;
  padding:12px;
  background:#f3f4f6
}
#chat{
  height:52vh;
  overflow:auto;
  background:#fff;
  border-radius:12px;
  padding:10px
}
.m{
  margin:8px 0;
  padding:8px 12px;
  border-radius:12px;
  max-width:85%;
  white-space:pre-wrap
}
.u{
  background:#2563eb;
  color:#fff;
  margin-left:auto
}
.a{background:#e5e7eb}
.row{
  display:flex;
  gap:8px;
  margin-top:10px
}
input{
  flex:1;
  min-width:0;
  padding:10px;
  border-radius:10px;
  border:1px solid #ccc
}
button{
  padding:10px 16px;
  border:none;
  border-radius:10px;
  background:#2563eb;
  color:#fff
}
.st{
  display:flex;
  gap:8px;
  flex-wrap:wrap;
  margin:10px 0
}
.st span{
  background:#fff;
  border-radius:8px;
  padding:6px 10px;
  font-size:.85rem
}
.chips button{
  background:#fff;
  color:#2563eb;
  border:1px solid #2563eb;
  padding:6px 10px;
  margin:3px;
  font-size:.8rem
}
</style>
</head>
<body>

<h3>🤖 Trợ lý nhà thông minh (Gemini)</h3>

<div class="st" id="st"></div>
<div id="chat"></div>

<div class="chips">
  <button onclick="ask('Trời tối quá, bật đèn nửa sáng')">Tối quá</button>
  <button onclick="ask('Phòng đang thế nào? Có nên bật quạt không?')">Phòng thế nào?</button>
  <button onclick="ask('Tôi đi ngủ đây, tắt hết và đóng cửa')">Đi ngủ</button>
</div>

<div class="row">
  <input id="msg" placeholder="Nhập hoặc đọc yêu cầu..."
         onkeydown="if(event.key==='Enter')send()">
  <button id="mic" onclick="speak()" type="button">🎙 Nói</button>
  <button onclick="send()">Gửi</button>
</div>

<div id="speechStatus" role="status" aria-live="polite"
     style="font-size:.85rem;margin:6px 2px;color:#374151"></div>

<script>
function add(t,c){
  const d=document.createElement('div');
  d.className='m '+c;
  d.innerText=t;
  chat.appendChild(d);
  chat.scrollTop=1e9;
  return d;
}

function showState(s){
  st.innerHTML=`
    <span>🌡 ${s.temp}°C</span>
    <span>💧 ${s.hum}%</span>
    <span>☀ ${s.lux} lux</span>
    <span>💡 ${s.light}</span>
    <span>🌀 ${s.fan?'BẬT':'tắt'}</span>
    <span>🚪 ${s.door?'MỞ':'đóng'}</span>
    <span>🔔 ${s.buzzer?'BẬT':'tắt'}</span>`;
}

function ask(t){
  msg.value=t;
  send();
}

function send(){
  const t=msg.value.trim();
  if(!t)return;

  msg.value='';
  add(t,'u');

  const w=add('...','a');

  fetch('/api/chat',{
    method:'POST',
    headers:{'Content-Type':'application/json'},
    body:JSON.stringify({message:t})
  })
  .then(r=>r.json())
  .then(d=>{
    w.innerText=d.reply+(d.applied?'\n⚙ '+d.applied:'');
    showState(d.state);
  })
  .catch(e=>w.innerText='Lỗi: '+e);
}

// Nhận dạng giọng nói tiếng Việt bằng Web Speech API.
const SpeechAPI =
  window.SpeechRecognition || window.webkitSpeechRecognition;

let recog=null;

if(!SpeechAPI){
  mic.disabled=true;
  speechStatus.textContent=
    'Trình duyệt không hỗ trợ nhận dạng giọng nói. Hãy nhập văn bản.';
}

function speak(){
  if(!SpeechAPI || recog)return;

  recog=new SpeechAPI();
  recog.lang='vi-VN';
  recog.continuous=false;
  recog.interimResults=false;
  recog.maxAlternatives=1;

  mic.disabled=true;
  speechStatus.textContent=
    'Đang nghe... Hãy nói yêu cầu tiếng Việt.';

  recog.onresult=e=>{
    const text=e.results[0][0].transcript.trim();
    speechStatus.textContent='Đã nhận: '+text;

    if(text){
      msg.value=text;
      send(); // Cùng đường POST /api/chat như gõ tay.
    }
  };

  recog.onerror=e=>{
    speechStatus.textContent='Lỗi nhận giọng nói: '+e.error;
  };

  recog.onend=()=>{
    recog=null;
    mic.disabled=false;
  };

  try{
    recog.start();
  }catch(e){
    speechStatus.textContent='Không bật được micro: '+e.message;
    recog=null;
    mic.disabled=false;
  }
}

fetch('/api/state')
  .then(r=>r.json())
  .then(showState);
</script>
</body>
</html>
)rawliteral";

float readLux() {
  float v = analogRead(LDR_PIN) / 4095.0 * 3.3;
  if (v > 3.29) v = 3.29;

  float r = 2000 * v / (1 - v / 3.3);
  return pow(50e3 * pow(10, 0.7) / r, 1 / 0.7);
}

void applyOutputs() {
  ledcWrite(0, st.light);
  digitalWrite(FAN_PIN, st.fan);

  // Servo 50Hz, do phan giai 12 bit.
  // 0 do = 500us, 90 do = 1450us.
  // 12 bit co 4096 muc, chu ky 20000us.
  const uint32_t servoPulseUs = st.door ? 1450UL : 500UL;
  const uint32_t servoDuty =
      servoPulseUs * 4096UL / 20000UL;

  ledcWrite(2, servoDuty);

  // Buzzer dung kenh PWM rieng, tranh xung dot LEDC.
  ledcWrite(4, st.buzzer ? 128 : 0);
}

void stateTo(JsonObject o) {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  o["temp"] = isnan(t) ? 0 : round(t * 10) / 10.0;
  o["hum"] = isnan(h) ? 0 : round(h);
  o["lux"] = round(readLux());

  o["light"] = st.light;
  o["fan"] = st.fan;
  o["door"] = st.door;
  o["buzzer"] = st.buzzer;
}

// Chỉ áp dụng hành động sau khi đã kiểm tra schema, kiểu số nguyên và phạm vi an toàn.
String applyActions(JsonObject a) {
  String log;

  if (!a["light"].isNull()) {
    st.light = constrain(a["light"].as<int>(), 0, 255);
    log += "den=" + String(st.light) + " ";
  }

  if (!a["fan"].isNull()) {
    st.fan = a["fan"].as<int>() == 1;
    log += String("quat=") + (st.fan ? "bat " : "tat ");
  }

  if (!a["door"].isNull()) {
    st.door = a["door"].as<int>() == 1;
    log += String("cua=") + (st.door ? "mo " : "dong ");
  }

  if (!a["buzzer"].isNull()) {
    st.buzzer = a["buzzer"].as<int>() == 1;
    log += String("coi=") + (st.buzzer ? "bat " : "tat ");
  }

  applyOutputs();
  return log;
}

void handleChat() {
  JsonDocument in;

  if (deserializeJson(in, server.arg("plain")) ||
      !in["message"].is<const char*>()) {
    server.send(
      400,
      "application/json",
      "{\"reply\":\"Yeu cau sai dinh dang\"}"
    );
    return;
  }

  String userMsg = in["message"].as<String>();

  if (userMsg.length() > 300)
    userMsg = userMsg.substring(0, 300);

  // Ngữ cảnh gửi cho AI: trạng thái + lịch sử ngắn + câu hỏi mới
  JsonDocument ctx;
  stateTo(ctx.to<JsonObject>());

  String ctxStr;
  serializeJson(ctx, ctxStr);

  String prompt =
      "Trạng thái và cảm biến hiện tại: " + ctxStr + "\n";

  if (histN) {
    prompt += "Hội thoại gần đây:\n";
    for (int i = 0; i < histN; i++)
      prompt += history[i] + "\n";
  }

  prompt += "Người dùng: " + userMsg;

  lcd.clear();
  lcd.print("AI dang xu ly...");

  String err;
  String raw = geminiGenerate(
    SYSTEM_PROMPT,
    prompt,
    true,
    err,
    300
  );

  JsonDocument out;
  String reply, applied;
  JsonDocument ai;

  if (raw.isEmpty()) {
    reply = "Lỗi gọi Gemini: " + err;
  }
  else if (deserializeJson(ai, raw)) {
    reply = "AI tra ve JSON khong hop le.";
  }
  else {
    String reason;

    if (!validateAiEnvelope(ai, reason)) {
      Serial.printf(
        "[SAFETY] Tu choi phan hoi: %s\n",
        reason.c_str()
      );

      reply = "Lenh AI khong hop le: " + reason;
    }
    else {
      reply = ai["reply"].as<String>();
      applied = applyActions(
        ai["actions"].as<JsonObject>()
      );
    }
  }

  Serial.printf(
    "USER: %s\nAI  : %s\nRAW : %s\nAPPLY: %s\n",
    userMsg.c_str(),
    reply.c_str(),
    raw.c_str(),
    applied.c_str()
  );

  // cập nhật lịch sử (giữ 6 dòng gần nhất)
  if (histN >= 6) {
    for (int i = 0; i < 4; i++)
      history[i] = history[i + 2];

    histN = 4;
  }

  history[histN++] = "Người dùng: " + userMsg;
  history[histN++] = "Trợ lý: " + reply;

  out["reply"] = reply;
  out["applied"] = applied;

  stateTo(out["state"].to<JsonObject>());

  String s;
  serializeJson(out, s);

  server.send(200, "application/json", s);

  lcd.clear();
  lcd.print(viToAscii(reply).substring(0, 16));
  lcd.setCursor(0, 1);

  lcd.printf(
    "D%3d Q%d C%d B%d",
    st.light,
    st.fan,
    st.door,
    st.buzzer
  );
}

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PIN, OUTPUT);

  // Kenh 0: Den, kenh 2: Servo, kenh 4: Buzzer
  ledcSetup(0, 5000, 8);
  ledcAttachPin(LIGHT_PIN, 0);

  ledcSetup(2, 50, 12);
  ledcAttachPin(DOOR_PIN, 2);

  ledcSetup(4, 1500, 8);
  ledcAttachPin(BUZZER, 4);

  dht.begin();

  Wire.begin(41, 40);
  lcd.init();
  lcd.backlight();
  lcd.print("Ket noi WiFi...");

  WiFi.begin("Wokwi-GUEST", "");

  while (WiFi.status() != WL_CONNECTED)
    delay(300);

  applyOutputs();

  server.on("/", []() {
    server.send_P(200, "text/html", PAGE);
  });

  server.on("/api/chat", HTTP_POST, handleChat);

  server.on("/api/state", []() {
    JsonDocument d;
    stateTo(d.to<JsonObject>());

    String s;
    serializeJson(d, s);

    server.send(200, "application/json", s);
  });

  server.begin();

  lcd.clear();
  lcd.print("localhost:8180");

  lcd.setCursor(0, 1);
  lcd.print("Proxy Mac:8787");
}

void loop() {
  server.handleClient();
}
