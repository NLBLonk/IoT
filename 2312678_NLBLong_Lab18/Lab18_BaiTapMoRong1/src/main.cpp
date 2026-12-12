/*
 * LAB 18 - BAI TAP MO RONG 1: DO THI LICH SU 60 GIAY
 * TFT ILI9341: CS10 / DC9 / RST8 / MOSI11 / SCK12 / MISO13
 * Bien tro ADC1 GPIO1. Khong xoa toan man hinh khi cap nhat.
 * Do thi luu 60 mau, moi giay mot mau va ve lai RIENG khung do thi.
 */
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <math.h>

#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8
#define POT_PIN 1

Adafruit_ILI9341 tft(TFT_CS, TFT_DC, TFT_RST);
const int CX=120, CY=130, R=90;
const int GRAPH_X=11, GRAPH_Y=273, GRAPH_W=218, GRAPH_H=39;
float lastAngle=-1;
uint8_t history[60]={0};
uint8_t countSamples=0, writeIndex=0;

void drawDialFace() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextSize(2);tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(30,8);tft.print("ESP32-S3 DASHBOARD");
  for(int i=0;i<=10;i++) {
    float a=PI+i*PI/10;
    tft.drawLine(CX+cos(a)*(R-10),CY+sin(a)*(R-10),
                 CX+cos(a)*R,CY+sin(a)*R,ILI9341_WHITE);
  }
  tft.drawCircle(CX,CY,R+2,ILI9341_DARKGREY);
  tft.fillCircle(CX,CY,6,ILI9341_RED);
  tft.drawRect(10,238,220,18,ILI9341_WHITE);
  tft.setTextSize(1);tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(11,260);tft.print("LICH SU 60 GIAY (0 - 100%)");
  tft.drawRect(10,272,220,41,ILI9341_DARKGREY);
}

void drawNeedle(float angle,uint16_t color) {
  int x=CX+cos(angle)*(R-16), y=CY+sin(angle)*(R-16);
  tft.drawLine(CX,CY,x,y,color);
  tft.drawLine(CX+1,CY,x+1,y,color);
}

void pushHistory(uint8_t value) {
  history[writeIndex]=value;
  writeIndex=(writeIndex+1)%60;
  if(countSamples<60)countSamples++;
}

void drawHistory() {
  // Chi ve lai vung do thi, khong fillScreen().
  tft.fillRect(GRAPH_X,GRAPH_Y,GRAPH_W,GRAPH_H,ILI9341_BLACK);
  for(int pct=25;pct<=75;pct+=25) {
    int y=GRAPH_Y+GRAPH_H-1-pct*(GRAPH_H-1)/100;
    tft.drawFastHLine(GRAPH_X,y,GRAPH_W,ILI9341_DARKGREY);
  }
  int prevX=-1, prevY=-1;
  for(int i=0;i<countSamples;i++) {
    // Mang vong: doc tu mau cu nhat, truc thoi gian cu -> moi.
    int idx=(writeIndex+60-countSamples+i)%60;
    int x=GRAPH_X+(i+60-countSamples)*(GRAPH_W-1)/59;
    int y=GRAPH_Y+GRAPH_H-1-(int)history[idx]*(GRAPH_H-1)/100;
    if(prevX>=0) tft.drawLine(prevX,prevY,x,y,ILI9341_YELLOW);
    else tft.drawPixel(x,y,ILI9341_YELLOW);
    prevX=x;prevY=y;
  }
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  tft.begin();tft.setRotation(0);
  drawDialFace();
  Serial.print("LAB 18 - MR1: do thi 60 giay, 1 mau/giay\r\n");
}

void loop() {
  static unsigned long drawAt=0,sampleAt=0;
  unsigned long now=millis();
  if(now-drawAt>=100) {
    drawAt=now;
    int raw=analogRead(POT_PIN);
    float pct=raw*100.0f/4095.0f;
    float angle=PI+pct/100.0f*PI;
    if(fabsf(angle-lastAngle)>0.01f) {
      if(lastAngle>=0)drawNeedle(lastAngle,ILI9341_BLACK);
      drawNeedle(angle,ILI9341_YELLOW);
      tft.fillCircle(CX,CY,6,ILI9341_RED);
      lastAngle=angle;
    }
    tft.setTextColor(ILI9341_WHITE,ILI9341_BLACK);
    tft.setTextSize(3);tft.setCursor(70,160);tft.printf("%5.1f%%",pct);
    tft.setTextSize(2);tft.setCursor(20,200);
    tft.printf("ADC %4d  %.2fV ",raw,raw*3.3f/4095.0f);
    int w=(int)(pct*216/100.0f);
    uint16_t col=pct<60?ILI9341_GREEN:pct<85?ILI9341_ORANGE:ILI9341_RED;
    tft.fillRect(12,240,w,14,col);
    tft.fillRect(12+w,240,216-w,14,ILI9341_BLACK);
  }
  if(now-sampleAt>=1000) {
    sampleAt=now;
    int raw=analogRead(POT_PIN);
    uint8_t pct=(uint8_t)(raw*100UL/4095UL);
    pushHistory(pct);
    drawHistory();
    Serial.printf("Giay=%lu | ADC=%d | Gia tri=%u%% | Mau=%u/60\r\n",
                  now/1000,raw,pct,countSamples);
  }
}
