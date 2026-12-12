/*
 * LAB 18 - BAI TAP MO RONG 3: HAI DONG HO DHT22 + LDR
 * TFT SPI: CS10 DC9 RST8 MOSI11 SCK12 MISO13.
 * DHT22 GPIO15 (Wokwi ESP32-S3 workaround), LDR AO GPIO2 (ADC1). Bien tro goc GPIO1 van giu tren mach.
 * DHT22 doc 2 giay/lan; LDR doc 200ms/lan. Cap nhat rieng kim/so.
 * Dong ho 1: nhiet do 0..50 C; dong ho 2: LDR 0..100% tu ADC.
 */
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <DHTesp.h>
#include <math.h>

#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8
#define DHT_PIN 15
#define LDR_PIN 2
#define RADIUS 75
#define CENTER_X 120

Adafruit_ILI9341 tft(TFT_CS,TFT_DC,TFT_RST);
DHTesp dht;

struct Dial {
  int cy;
  float minimum,maximum;
  float oldAngle;
  uint16_t needleColor;
};
Dial tempDial={130,0,50,-1,ILI9341_ORANGE};
Dial lightDial={270,0,100,-1,ILI9341_YELLOW};

void drawDialFace(const Dial& dial) {
  tft.drawCircle(CENTER_X,dial.cy,RADIUS+2,ILI9341_DARKGREY);
  for(int i=0;i<=10;i++) {
    float a=PI+i*PI/10;
    int x1=CENTER_X+cos(a)*(RADIUS-9);
    int y1=dial.cy+sin(a)*(RADIUS-9);
    int x2=CENTER_X+cos(a)*RADIUS;
    int y2=dial.cy+sin(a)*RADIUS;
    tft.drawLine(x1,y1,x2,y2,ILI9341_WHITE);
  }
  tft.fillCircle(CENTER_X,dial.cy,5,ILI9341_RED);
}

void paintNeedle(const Dial& dial,float angle,uint16_t color) {
  int x=CENTER_X+cos(angle)*(RADIUS-14);
  int y=dial.cy+sin(angle)*(RADIUS-14);
  tft.drawLine(CENTER_X,dial.cy,x,y,color);
  tft.drawLine(CENTER_X+1,dial.cy,x+1,y,color);
}

void updateDial(Dial& dial,float value,const char* format) {
  float normalized=(value-dial.minimum)/(dial.maximum-dial.minimum);
  normalized=constrain(normalized,0.0f,1.0f);
  float angle=PI+normalized*PI;
  if(dial.oldAngle<0||fabsf(angle-dial.oldAngle)>0.01f) {
    if(dial.oldAngle>=0)paintNeedle(dial,dial.oldAngle,ILI9341_BLACK);
    paintNeedle(dial,angle,dial.needleColor);
    tft.fillCircle(CENTER_X,dial.cy,5,ILI9341_RED);
    dial.oldAngle=angle;
  }
  // Chi cap nhat vung so; khong xoá toan man hinh.
  tft.fillRect(60,dial.cy+10,125,18,ILI9341_BLACK);
  tft.setTextSize(2);tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(82,dial.cy+10);tft.printf(format,value);
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  dht.setup(DHT_PIN,DHTesp::DHT22);
  Serial.printf("DHT22: GPIO%d, chu ky doc %d ms\n",DHT_PIN,dht.getMinimumSamplingPeriod());
  tft.begin();tft.setRotation(0);
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextSize(2);tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(16,8);tft.print("DHT22: NHIET DO");
  tft.setCursor(33,164);tft.print("LDR: ANH SANG");
  drawDialFace(tempDial);
  drawDialFace(lightDial);
  Serial.print("LAB 18 - MR3: DHT22 GPIO15 / LDR AO GPIO2\r\n");
}

void loop() {
  static unsigned long lastLdr=0,lastDht=0;
  unsigned long now=millis();
  if(now-lastLdr>=200) {
    lastLdr=now;
    int raw=analogRead(LDR_PIN);
    float pct=raw*100.0f/4095.0f;
    updateDial(lightDial,pct,"%.1f%%");
  }
  if(now-lastDht>=2000) {
    lastDht=now;
    TempAndHumidity data=dht.getTempAndHumidity();
    if(isnan(data.temperature) || isnan(data.humidity)) {
      Serial.printf("DHT22: LOI DOC CAM BIEN | status=%s | gpio=%d\n",
                    dht.getStatusString(), DHT_PIN);
    } else {
      updateDial(tempDial,data.temperature,"%.1f C");
      Serial.printf("Nhiet do=%.1f C | Do am=%.1f%% | LDR=%d\r\n",
                    data.temperature,data.humidity,analogRead(LDR_PIN));
    }
  }
}
