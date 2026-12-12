/*
 * Lab51 - BTMR2: EWMA từng kênh + Mahalanobis đa biến 3 chiều.
 * Nhận dạng đồng biến bất thường, covariance EWMA có regularization.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include "mahalanobis.hpp"

#define NTC_PIN 2
#define GAS_PIN 9
#define VIB_PIN 1
#define LED_PIN 17
#define BUZZER 18
#define BTN_PIN 4
LiquidCrystal_I2C lcd(0x27,16,2);

struct Detector {
  float alpha,zTh,minStd,mu=0,var=0,z=0;
  int n=0,streak=0;
  bool anomaly=false;
  Detector(float a,float t,float s):alpha(a),zTh(t),minStd(s) {}
  void reset(){mu=var=z=0; n=streak=0; anomaly=false;}
  void update(float x){
    if(n<30){++n;float d=x-mu;mu+=d/n;var+=(d*(x-mu)-var)/n;z=0;streak=0;anomaly=false;return;}
    z=fabsf(x-mu)/fmaxf(sqrtf(fmaxf(var,0)),minStd);
    streak=z>zTh?streak+1:0;anomaly=streak>=3;
    if(z<zTh){float d=x-mu;mu+=alpha*d;var=(1-alpha)*(var+alpha*d*d);}
  }
};
Detector det[3]={Detector(.02,4,.2),Detector(.02,4,20),Detector(.05,4,30)};
Mahalanobis3 mahal;

float readTemp(){
  float a=constrain(analogRead(NTC_PIN),1,4094);
  return 1/(logf(1/(4095.0f/a-1))/3950+1/298.15f)-273.15f;
}
void setup(){
  Serial.begin(115200);pinMode(LED_PIN,OUTPUT);pinMode(BTN_PIN,INPUT_PULLUP);
  Wire.begin(41,40);lcd.init();lcd.backlight();lcd.print("Dang hoc 3s...");
}
void loop(){
  static bool wasHeld=false;
  bool held=digitalRead(BTN_PIN)==LOW;
  if(held&&!wasHeld){for(auto& d:det)d.reset(); mahal.reset();lcd.clear();lcd.print("Hoc lai...");}
  wasHeld=held;
  static unsigned long t=0;
  if(millis()-t<100)return;
  t=millis();
  float x[3]={readTemp(),(float)analogRead(GAS_PIN),(float)analogRead(VIB_PIN)};
  mahal.update(x);
  bool ewma=false;
  for(int i=0;i<3;i++){det[i].update(x[i]);ewma|=det[i].anomaly;}
  bool alarm=ewma||mahal.anomaly;
  digitalWrite(LED_PIN,alarm?HIGH:LOW);
  if(alarm)tone(BUZZER,1800);else noTone(BUZZER);
  Serial.printf("temp:%.2f gas:%.0f vib:%.0f z_temp:%.2f z_gas:%.2f z_vib:%.2f mahal:%.2f ewma:%d multi:%d alarm:%d\n",
                x[0],x[1],x[2],det[0].z,det[1].z,det[2].z,
                mahal.distance,(int)ewma,(int)mahal.anomaly,(int)alarm);
  static unsigned long tl=0;
  if(millis()-tl>=400){
    tl=millis();char msg[17];
    lcd.setCursor(0,0);lcd.print("                ");lcd.setCursor(0,0);
    snprintf(msg,sizeof(msg),"Mahal D:%5.2f",mahal.distance);lcd.print(msg);
    lcd.setCursor(0,1);lcd.print("                ");lcd.setCursor(0,1);
    if(mahal.n<30)lcd.print("Dang hoc...");
    else if(mahal.anomaly)lcd.print("MAHAL: CANH BAO");
    else if(ewma)lcd.print("EWMA: CANH BAO");
    else lcd.print("He thong: OK");
  }
}
