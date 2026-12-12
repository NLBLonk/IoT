/*
 * Lab51 - BTMR1: EWMA z-score + phát hiện tốc độ tăng nhiệt độ/khí.
 * Sơ đồ dây giữ nguyên so với Lab gốc.
 * Cảnh báo cháy âm ỉ bằng đạo hàm có lọc, không phải chẩn đoán cháy thực.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

#define NTC_PIN 2
#define GAS_PIN 9
#define VIB_PIN 1
#define LED_PIN 17
#define BUZZER 18
#define BTN_PIN 4

LiquidCrystal_I2C lcd(0x27, 16, 2);

struct Detector {
  const char* name;
  float alpha, zTh, minStd;
  float mu=0, var=0, z=0;
  int n=0, streak=0;
  bool anomaly=false;
  Detector(const char* nm, float a, float zt, float ms)
    : name(nm), alpha(a), zTh(zt), minStd(ms) {}
  void reset() { mu=var=z=0; n=streak=0; anomaly=false; }
  void update(float x) {
    if (n < 30) {
      ++n;
      float d=x-mu;
      mu+=d/n;
      var+=(d*(x-mu)-var)/n;
      z=0; streak=0; anomaly=false;
      return;
    }
    float sd=fmaxf(sqrtf(fmaxf(var,0)), minStd);
    z=fabsf(x-mu)/sd;
    streak=(z>zTh)?streak+1:0;
    anomaly=(streak>=3);
    if (z<zTh) { // Không học từ điểm bất thường.
      float d=x-mu;
      mu+=alpha*d;
      var=(1-alpha)*(var+alpha*d*d);
    }
  }
};

Detector det[3] = {
  Detector("temp",0.02f,4,0.2f),
  Detector("gas",0.02f,4,20),
  Detector("vib",0.05f,4,30)
};

/* Lấy chênh lệch so với 5 giây trước, rồi lọc EWMA đạo hàm.
 * Báo khi cùng tăng chậm đủ lâu (chỉ báo xu hướng) hoặc một kênh tăng nhanh.
 * Các ngưỡng theo dữ liệu mô phỏng ADC, cần hiệu chuẩn nếu dùng phần cứng thật.
 */
class TrendDetector {
public:
  static const int WINDOW=50; // 50 mẫu @ 10 Hz ~ 5 giây
  float tempRate=0, gasRate=0;
  bool warning=false;
  void reset() {
    count_=pos_=persistent_=fastCount_=0;
    tempRate=gasRate=0;
    warning=false;
  }
  void update(float temp, float gas) {
    if (!isfinite(temp) || !isfinite(gas)) return;
    if (count_ < WINDOW) {
      tempBuf_[pos_]=temp; gasBuf_[pos_]=gas;
      pos_=(pos_+1)%WINDOW; ++count_;
      return;
    }
    const float prevTemp=tempBuf_[pos_], prevGas=gasBuf_[pos_];
    tempBuf_[pos_]=temp; gasBuf_[pos_]=gas;
    pos_=(pos_+1)%WINDOW;
    float rawTR=(temp-prevTemp)/5.0f; // do WINDOW * 100 ms = 5 s
    float rawGR=(gas-prevGas)/5.0f;
    tempRate += 0.15f*(rawTR-tempRate);
    gasRate += 0.15f*(rawGR-gasRate);
    // Đồng tăng chậm liên tục 2 giây => cảnh báo cháy âm ỉ.
    bool slowRise=(tempRate>0.06f && gasRate>3.0f);
    // Hoặc một kênh tăng nhanh tối thiểu 1 giây.
    bool fastRise=(tempRate>0.30f || gasRate>20.0f);
    persistent_=slowRise?persistent_+1:0;
    fastCount_=fastRise?fastCount_+1:0;
    warning=(persistent_>=20 || fastCount_>=10);
  }
private:
  float tempBuf_[WINDOW]={0};
  float gasBuf_[WINDOW]={0};
  int pos_=0,count_=0,persistent_=0,fastCount_=0;
};
TrendDetector trend;

float readTemp() {
  float a=constrain(analogRead(NTC_PIN),1,4094);
  return 1/(logf(1/(4095.0f/a-1))/3950+1/298.15f)-273.15f;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN,OUTPUT);
  pinMode(BTN_PIN,INPUT_PULLUP);
  Wire.begin(41,40);
  lcd.init(); lcd.backlight(); lcd.print("Dang hoc 3s...");
}

void loop() {
  static bool held=false;
  bool pressed=(digitalRead(BTN_PIN)==LOW);
  if (pressed && !held) {
    for (auto& d:det) d.reset();
    trend.reset();
    lcd.clear(); lcd.print("Hoc lai...");
  }
  held=pressed;
  static unsigned long t=0;
  if (millis()-t < 100) return;
  t=millis();
  float x[3]={readTemp(),(float)analogRead(GAS_PIN),(float)analogRead(VIB_PIN)};
  bool ewmaAlarm=false;
  for(int i=0;i<3;i++) {
    det[i].update(x[i]); ewmaAlarm|=det[i].anomaly;
  }
  trend.update(x[0],x[1]);
  bool alarm=ewmaAlarm||trend.warning;
  digitalWrite(LED_PIN,alarm?HIGH:LOW);
  if(alarm) tone(BUZZER,1800); else noTone(BUZZER);

  Serial.printf("temp:%.2f gas:%.0f vib:%.0f z_temp:%.2f z_gas:%.2f z_vib:%.2f "
                "dtemp:%.3f dgas:%.2f trend:%d alarm:%d\n",
                x[0],x[1],x[2],det[0].z,det[1].z,det[2].z,
                trend.tempRate,trend.gasRate,(int)trend.warning,(int)alarm);
  static unsigned long tl=0;
  if(millis()-tl>=400) {
    tl=millis();
    lcd.setCursor(0,0);
    char line[17];
    snprintf(line,sizeof(line),"dT%4.2f dG%4.0f",trend.tempRate,trend.gasRate);
    lcd.print("                "); lcd.setCursor(0,0); lcd.print(line);
    lcd.setCursor(0,1);
    lcd.print("                "); lcd.setCursor(0,1);
    if(det[0].n<30) lcd.print("Dang hoc...");
    else if(trend.warning) lcd.print("TREND: CANH BAO");
    else if(ewmaAlarm) lcd.print("EWMA: CANH BAO");
    else lcd.print("He thong: OK");
  }
}
