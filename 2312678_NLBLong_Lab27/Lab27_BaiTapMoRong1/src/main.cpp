/*
 * LAB 27 - MQ-2 bao ro ri khi gas
 * Board: ESP32-S3-DevKitC-1 | Wokwi + PlatformIO
 * Phan: bai tap mo rong 1
 * GPIO MQ2 AO=2, DO=15, LCD SDA=41 SCL=40,
 * buzzer=18, LED do=17, relay=39.
 * Mo hinh hoc tap, KHONG dung lam thiet bi bao gas an toan thuc te.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

#define MQ2_AOUT 2
#define MQ2_DOUT 15
#define LED_RED 17
#define BUZZER_PIN 18
#define RELAY_PIN 39
#define I2C_SDA 41
#define I2C_SCL 40

LiquidCrystal_I2C lcd(0x27, 16, 2);

enum GasLevel { SAFE=0, WARNING=1, DANGER=2 };
GasLevel gasLevel=SAFE;
const uint32_t CALIBRATION_MS=3000;
const uint32_t SAMPLE_MS=100;
const uint32_t DISPLAY_MS=300;
const uint32_t LOG_MS=1000;
const uint8_t BUZZER_CH=0;

uint32_t calibrationStart=0, lastSample=0, lastDisplay=0, lastLog=0;
uint32_t calibrationSum=0;
uint16_t calibrationCount=0;
float baselineADC=0.0f, ratio=1.0f;
int rawADC=0;
bool calibrated=false;
float rsBaseline=0.0f;
float rZero=1.0f, estimatedPPM=400.0f;
constexpr float VCC_SIM=3.3f;
constexpr float RL_KOHM=5.0f;
// Xap xi duong LPG dang log-log: ppm = A * (Rs/R0)^B.
constexpr float LPG_A=574.25f;
constexpr float LPG_B=-2.222f;
constexpr float REFERENCE_PPM=400.0f;


const char* levelName(GasLevel value) {
  switch(value) {
    case WARNING: return "CHU Y";
    case DANGER: return "NGUY HIEM";
    default: return "AN TOAN";
  }
}

void displayLine(int row, const char* value) {
  lcd.setCursor(0, row);
  char padded[17];
  snprintf(padded,sizeof(padded),"%-16.16s",value);
  lcd.print(padded);
}

void updateAlarmOutputs() {
  // Relay Wokwi duoc dat transistor=pnp: GPIO39 HIGH -> COM noi NO.
  bool fanOn=calibrated && gasLevel>=WARNING;
  digitalWrite(RELAY_PIN, fanOn ? HIGH : LOW);
  bool danger=calibrated && gasLevel==DANGER;
  digitalWrite(LED_RED, danger && (millis()/250)%2);
  
  // Coi keu ngat quang; chuong trinh khong dung delay().
  static bool buzzerWasOn=false;
  bool buzzerOn=danger && true && millis()%700 < 280;
  if(buzzerOn!=buzzerWasOn) {
    ledcWriteTone(BUZZER_CH,buzzerOn?1900:0);
    buzzerWasOn=buzzerOn;
  }
}

float resistanceFromADC(float adc) {
  // ADC vao 12-bit va MQ2 simulator cap 3V3; chan ADC khong vuot 3.3V.
  float volt=constrain(adc,1.0f,4090.0f)*VCC_SIM/4095.0f;
  return RL_KOHM*(VCC_SIM/volt-1.0f);
}

void sampleGas() {
  rawADC=analogRead(MQ2_AOUT);
  if(!calibrated) {
    calibrationSum+=(uint32_t)rawADC;
    calibrationCount++;
    if(millis()-calibrationStart>=CALIBRATION_MS) {
      baselineADC=calibrationCount? ((float)calibrationSum/calibrationCount):1.0f;
      if(baselineADC<1.0f) baselineADC=1.0f;
      calibrated=true;
      Serial.printf("Hieu chuan xong: ADC nen=%.1f (%u mau)\r\n", baselineADC,calibrationCount);
      rsBaseline=resistanceFromADC(baselineADC);
      // R0 suy ra tu moc gia dinh 400 ppm Wokwi, KHONG la hieu chuan ppm thuc te.
      float refRatio=powf(REFERENCE_PPM/LPG_A,1.0f/LPG_B);
      rZero=rsBaseline/refRatio;
      Serial.printf("R0 (gia lap)=%.3f kOhm | ref=%.0f ppm\r\n",rZero,REFERENCE_PPM);
    }
    return;
  }
  ratio=(float)rawADC/baselineADC;
  GasLevel oldLevel=gasLevel;
  float rs=resistanceFromADC(rawADC);
  estimatedPPM=constrain(LPG_A*powf(rs/rZero,LPG_B),0.0f,20000.0f);
  gasLevel=estimatedPPM>=1200.0f?DANGER:(estimatedPPM>=700.0f?WARNING:SAFE);
  if(gasLevel!=oldLevel) {
    Serial.printf("DOI MUC: %s -> %s | ADC=%d | ratio=%.2f\r\n",levelName(oldLevel),levelName(gasLevel),rawADC,ratio);
    
  }
}

void displayStatus() {
  char line[32];
  if(!calibrated) {
    displayLine(0,"MQ-2 HIEU CHUAN");
    unsigned remain=millis()-calibrationStart>=CALIBRATION_MS?0:(CALIBRATION_MS-(millis()-calibrationStart)+999)/1000;
    snprintf(line,sizeof(line),"Con %u giay",remain);
    displayLine(1,line);
    return;
  }
  snprintf(line,sizeof(line),"LPG ~%.0f ppm",estimatedPPM);
  displayLine(0,line);
  snprintf(line,sizeof(line),"%s",levelName(gasLevel));
  displayLine(1,line);
}

void setup() {
  Serial.begin(115200);
  pinMode(MQ2_DOUT,INPUT);
  pinMode(RELAY_PIN,OUTPUT);
  pinMode(LED_RED,OUTPUT);
  digitalWrite(RELAY_PIN,LOW);
  digitalWrite(LED_RED,LOW);
  analogReadResolution(12);
  analogSetPinAttenuation(MQ2_AOUT,ADC_11db);
  ledcSetup(BUZZER_CH,1900,8);
  ledcAttachPin(BUZZER_PIN,BUZZER_CH);
  ledcWriteTone(BUZZER_CH,0);
  Wire.begin(I2C_SDA,I2C_SCL);
  lcd.init();
  lcd.backlight();
  calibrationStart=millis();
  
  Serial.println("LAB 27 - MO RONG 1 - PPM LOG LOG\r\nHieu chuan trong 3 giay: giu MQ-2 o ppm nen.\r\n");
  displayStatus();
}

void loop() {
  uint32_t now=millis();
  if(now-lastSample>=SAMPLE_MS) {
    lastSample=now;
    sampleGas();
  }
  
  updateAlarmOutputs();
  if(now-lastDisplay>=DISPLAY_MS) {
    lastDisplay=now;
    displayStatus();
  }
  if(calibrated && now-lastLog>=LOG_MS) {
    lastLog=now;
    Serial.printf("ADC=%d | Rs/R0=%.3f | LPG~%.0f ppm | %s\r\n",rawADC,resistanceFromADC(rawADC)/rZero,estimatedPPM,levelName(gasLevel));
  }
}
