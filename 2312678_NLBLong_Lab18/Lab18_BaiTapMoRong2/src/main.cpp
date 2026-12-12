/*
 * LAB 18 - BAI TAP MO RONG 2: NUT AO TREN TFT CAM UNG
 * Board Wokwi: board-ili9341-cap-touch (TFT SPI + FT6206 I2C)
 * SPI: CS10 DC9 RST8 MOSI11 SCK12 MISO13
 * Touch I2C: SDA41, SCL40. Bien tro GPIO1 giu nguyen.
 * Cham nut PAUSE/RESUME tren TFT de dong bang/tiep tuc dashboard.
 */
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Adafruit_FT6206.h>
#include <math.h>

#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8
#define POT_PIN 1
#define TOUCH_SDA 41
#define TOUCH_SCL 40

Adafruit_ILI9341 tft(TFT_CS,TFT_DC,TFT_RST);
Adafruit_FT6206 touch;
const int CX=120,CY=130,R=90;
const int BUTTON_X=26,BUTTON_Y=277,BUTTON_W=188,BUTTON_H=36;
float lastAngle=-1;
bool paused=false,touchReady=false,wasTouched=false;

void drawDialFace() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_CYAN);tft.setTextSize(2);
  tft.setCursor(30,8);tft.print("ESP32-S3 DASHBOARD");
  for(int i=0;i<=10;i++) {
    float a=PI+i*PI/10;
    tft.drawLine(CX+cos(a)*(R-10),CY+sin(a)*(R-10),
                 CX+cos(a)*R,CY+sin(a)*R,ILI9341_WHITE);
  }
  tft.drawCircle(CX,CY,R+2,ILI9341_DARKGREY);
  tft.fillCircle(CX,CY,6,ILI9341_RED);
  tft.drawRect(10,250,220,20,ILI9341_WHITE);
}

void drawNeedle(float angle,uint16_t color) {
  int x=CX+cos(angle)*(R-16),y=CY+sin(angle)*(R-16);
  tft.drawLine(CX,CY,x,y,color);
  tft.drawLine(CX+1,CY,x+1,y,color);
}

void drawVirtualButton() {
  uint16_t background=paused?ILI9341_GREEN:ILI9341_BLUE;
  tft.fillRoundRect(BUTTON_X,BUTTON_Y,BUTTON_W,BUTTON_H,7,background);
  tft.drawRoundRect(BUTTON_X,BUTTON_Y,BUTTON_W,BUTTON_H,7,ILI9341_WHITE);
  tft.setTextColor(ILI9341_WHITE);tft.setTextSize(2);
  tft.setCursor(paused?84:87,BUTTON_Y+10);
  tft.print(paused?"RESUME":"PAUSE");
}

void checkTouch() {
  if(!touchReady)return;
  bool pressed=touch.touched()>0;
  // Chi xu ly 1 lan cho moi lan cham; khong lap neu giu tay tren man hinh.
  if(pressed&&!wasTouched) {
    TS_Point p=touch.getPoint();
    // FT6206 tren Wokwi: truc Y dao chieu so voi TFT khi rotation=0.
    // Chuyen ve he toa do man hinh 240x320 truoc khi kiem tra nut.
    int x=p.x;
    int y=tft.height()-1-p.y;
    Serial.printf("Touch raw x=%d y=%d -> TFT x=%d y=%d\r\n",p.x,p.y,x,y);
    if(x>=BUTTON_X&&x<BUTTON_X+BUTTON_W&&
       y>=BUTTON_Y&&y<BUTTON_Y+BUTTON_H) {
      paused=!paused;
      drawVirtualButton();
      Serial.printf("Dashboard: %s\r\n",paused?"PAUSE":"RESUME");
    }
  }
  wasTouched=pressed;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  Wire.begin(TOUCH_SDA,TOUCH_SCL);
  tft.begin();tft.setRotation(0);
  drawDialFace();drawVirtualButton();
  touchReady=touch.begin(40);
  if(touchReady)Serial.print("FT6206 0x38 OK, cham nut ao!\r\n");
  else Serial.print("KHONG PHAT HIEN FT6206 - kiem tra SDA41/SCL40\r\n");
}

void loop() {
  checkTouch();
  static unsigned long lastUpdate=0;
  if(millis()-lastUpdate<100)return;
  lastUpdate=millis();
  if(paused)return;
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
  int w=(int)(pct*216.0f/100.0f);
  uint16_t col=pct<60?ILI9341_GREEN:pct<85?ILI9341_ORANGE:ILI9341_RED;
  tft.fillRect(12,252,w,16,col);
  tft.fillRect(12+w,252,216-w,16,ILI9341_BLACK);
}
