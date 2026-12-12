/*
 * Lab51 - BTMR3: đối chiếu cảnh báo EWMA trên ESP32 với IsolationForest server.
 * ESP32 gửi telemetry 3 kênh + nhãn EWMA qua MQTT (QoS0) mỗi 500 ms.
 * Trên server, chạy server/compare_isolation_forest.py; Lab54 không được cung cấp.
 * Broker công cộng chỉ dành cho dữ liệu mô phỏng, không gửi thông tin nhạy cảm.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <math.h>

#define NTC_PIN 2
#define GAS_PIN 9
#define VIB_PIN 1
#define LED_PIN 17
#define BUZZER 18
#define BTN_PIN 4

// Wi-Fi của Wokwi; trên thiết bị thật hãy thay bằng mạng thử nghiệm của bạn.
const char* WIFI_SSID="Wokwi-GUEST";
const char* WIFI_PASS="";
const char* MQTT_HOST="broker.hivemq.com";
const uint16_t MQTT_PORT=1883;

LiquidCrystal_I2C lcd(0x27,16,2);
WiFiClient socketClient;
PubSubClient mqtt(socketClient);
char topic[100];
char clientId[44];

struct Detector {
  float alpha,zTh,minStd,mu=0,var=0,z=0;
  int n=0,streak=0;
  bool anomaly=false;
  Detector(float a,float t,float s):alpha(a),zTh(t),minStd(s) {}
  void reset(){mu=var=z=0;n=streak=0;anomaly=false;}
  void update(float x){
    if(n<30){++n;float d=x-mu;mu+=d/n;var+=(d*(x-mu)-var)/n;z=0;streak=0;anomaly=false;return;}
    z=fabsf(x-mu)/fmaxf(sqrtf(fmaxf(var,0)),minStd);
    streak=z>zTh?streak+1:0;anomaly=(streak>=3);
    if(z<zTh){float d=x-mu;mu+=alpha*d;var=(1-alpha)*(var+alpha*d*d);}
  }
};
Detector det[3]={Detector(.02f,4,.2f),Detector(.02f,4,20),Detector(.05f,4,30)};

float readTemp(){
  float a=constrain(analogRead(NTC_PIN),1,4094);
  return 1/(logf(1/(4095.0f/a-1))/3950+1/298.15f)-273.15f;
}
void connectNetwork() {
  static unsigned long lastWifi=0,lastMqtt=0;
  unsigned long now=millis();
  if(WiFi.status()!=WL_CONNECTED){
    if(now-lastWifi>=10000) {
      lastWifi=now;
      Serial.println("[WiFi] Dang ket noi...");
      WiFi.begin(WIFI_SSID,WIFI_PASS,6);
    }
    return;
  }
  if(!mqtt.connected() && now-lastMqtt>=5000){
    lastMqtt=now;
    bool ok=mqtt.connect(clientId);
    Serial.printf("[MQTT] %s (state=%d)\n",ok?"ONLINE":"OFFLINE",mqtt.state());
  }
  if(mqtt.connected()) mqtt.loop();
}

void setup(){
  Serial.begin(115200);
  pinMode(LED_PIN,OUTPUT);pinMode(BTN_PIN,INPUT_PULLUP);
  Wire.begin(41,40);lcd.init();lcd.backlight();lcd.print("Dang hoc 3s...");
  uint32_t id=(uint32_t)(ESP.getEfuseMac()&0xFFFFFFFFULL);
  snprintf(clientId,sizeof(clientId),"lab51-%08lX",(unsigned long)id);
  snprintf(topic,sizeof(topic),"dlu/lab51/2312678/%08lX/telemetry",(unsigned long)id);
  mqtt.setServer(MQTT_HOST,MQTT_PORT);
  // Bắt đầu kết nối không chặn vòng lấy mẫu đầu tiên.
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID,WIFI_PASS,6);
  Serial.printf("[MQTT] broker=%s:%u topic=%s\n",MQTT_HOST,MQTT_PORT,topic);
  Serial.println("CSV,ms,temp,gas,vib,ewma_alert");
}
void loop(){
  connectNetwork();
  static bool wasHeld=false;
  bool held=digitalRead(BTN_PIN)==LOW;
  if(held&&!wasHeld){for(auto& d:det)d.reset();lcd.clear();lcd.print("Hoc lai...");}
  wasHeld=held;
  static unsigned long t=0;
  unsigned long now=millis();
  if(now-t<100)return;
  t=now;
  float x[3]={readTemp(),(float)analogRead(GAS_PIN),(float)analogRead(VIB_PIN)};
  bool alarm=false;
  for(int i=0;i<3;i++){det[i].update(x[i]);alarm|=det[i].anomaly;}
  digitalWrite(LED_PIN,alarm?HIGH:LOW);
  if(alarm)tone(BUZZER,1800);else noTone(BUZZER);
  Serial.printf("temp:%.2f gas:%.0f vib:%.0f z_temp:%.2f z_gas:%.2f z_vib:%.2f ewma:%d\n",
                x[0],x[1],x[2],det[0].z,det[1].z,det[2].z,(int)alarm);
  static unsigned long lastPublish=0;
  if(now-lastPublish>=500){
    lastPublish=now;
    // Log CSV để kiểm thử server offline ngay cả khi không có mạng.
    Serial.printf("CSV,%lu,%.3f,%.1f,%.1f,%d\n",now,x[0],x[1],x[2],(int)alarm);
    if(mqtt.connected()){
      char payload[172];
      snprintf(payload,sizeof(payload),
        "{\"ms\":%lu,\"temp\":%.3f,\"gas\":%.1f,\"vib\":%.1f,\"ewma_alert\":%d}",
        now,x[0],x[1],x[2],(int)alarm);
      bool ok=mqtt.publish(topic,payload,false); // QoS0: không bảo đảm server đã nhận
      Serial.printf("[MQTT] publish %s\n",ok?"queued":"FAILED");
    }
  }
  static unsigned long tl=0;
  if(now-tl>=400){
    tl=now;
    lcd.setCursor(0,0);lcd.print("                ");lcd.setCursor(0,0);
    char line[17];snprintf(line,sizeof(line),"T%4.1f G%4.0f",x[0],x[1]);lcd.print(line);
    lcd.setCursor(0,1);lcd.print("                ");lcd.setCursor(0,1);
    if(det[0].n<30)lcd.print("Dang hoc...");
    else lcd.print(alarm?"EWMA: CANH BAO":"EWMA: OK");
  }
}
