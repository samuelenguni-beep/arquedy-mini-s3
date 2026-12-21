#pragma once
#include <Adafruit_ILI9341.h>
#include "FT6336.h"
#include <esp32-hal-rgb-led.h>
#include "TouchInput.h"
#include "SoundS3.h"
namespace ui {
SPIClass displaySPI(HSPI);
Adafruit_ILI9341 lcd(&displaySPI,46,10,-1);
arq::Finger finger;
bool touchOK=false;
int applied=-1;
bool panelAsleep=false;
uint16_t faceColor=0;
void light(int value){
  if(applied==value)return;
  // The ILI9341 keeps its frame memory in sleep; wake it before the backlight returns.
  if(value && panelAsleep){
    lcd.sendCommand(ILI9341_SLPOUT);delay(120);lcd.sendCommand(ILI9341_DISPON);panelAsleep=false;
  }
  analogWrite(45,value);
  if(!value && applied>0){lcd.sendCommand(ILI9341_DISPOFF);lcd.sendCommand(ILI9341_SLPIN);panelAsleep=true;}
  applied=value;
}
void rgb(uint16_t c){
  static int last=-1;
  if(last==c)return;
  last=c;
  rgbLedWrite(42,(c>>11)*60/31,((c>>5)&63)*60/63,(c&31)*60/31);
}
constexpr uint8_t touchAddr=0x38;
uint32_t retryAt=0;
bool ftRead(uint8_t reg,uint8_t *data,size_t count){
  Wire.beginTransmission(touchAddr);
  Wire.write(reg);
  if(Wire.endTransmission(false)!=0 || Wire.requestFrom(touchAddr,count)!=count)return false;
  for(size_t i=0;i<count;i++)data[i]=Wire.read();
  return true;
}
bool ftWrite(uint8_t reg,uint8_t value){
  Wire.beginTransmission(touchAddr);
  Wire.write(reg);Wire.write(value);
  return Wire.endTransmission()==0;
}
bool startTouch(){
  digitalWrite(18,LOW);delay(12);digitalWrite(18,HIGH);delay(300);
  uint8_t id=0,status=0;
  for(int attempt=0;attempt<3;attempt++){
    if(ftRead(2,&status,1)){
      ftRead(0xa3,&id,1); // Informational only: FT6336G revisions differ.
      ftWrite(0x00,0); // normal mode
      ftWrite(0xa4,0); // polling
      Serial.printf("FT6336 0x38 OK, ID 0x%02X\n",id);
      return true;
    }
    delay(40);
  }
  retryAt=millis();
  Serial.println("FT6336 0x38 sem resposta");
  return false;
}
// Off mode only: the controller ignores touches until the next reset on GPIO 18.
void touchSleep(){if(touchOK)ftWrite(0xa5,3);}
ft6336::Result point(int &x,int &y){
  static int failures=0;
  if(!touchOK){
    if(millis()-retryAt<5000)return ft6336::ERROR;
    touchOK=startTouch();
    if(!touchOK)return ft6336::ERROR;
  }
  uint8_t data[5];
  if(!ftRead(2,data,sizeof data)){
    if(++failures>=4){failures=0;touchOK=false;retryAt=millis();}
    return ft6336::ERROR;
  }
  failures=0;
  return ft6336::decode(data,x,y);
}
void boardBegin(){
  Serial.begin(115200);
  pinMode(45,OUTPUT);light(0);rgb(0);
  displaySPI.begin(12,13,11,10);
  lcd.begin(40000000);lcd.setRotation(1);
  lcd.invertDisplay(true); // IPS ILI9341V, keep rotation 1 BGR order
  lcd.fillScreen(0);light(48);
  Wire.begin(16,15,100000);
  pinMode(17,INPUT_PULLUP);pinMode(18,OUTPUT);
  touchOK=startTouch();
  sound::begin();
  if(!sound::worker)Serial.println("Falha I2S / ES8311 0x18");
  // Visual check independent of the pet palette and the WS2812.
  const uint16_t bars[]={0xf800,0x07e0,0x001f,0xffff,0x0000};
  for(int i=0;i<5;i++)lcd.fillRect(10+60*i,48,60,60,bars[i]);
  lcd.drawRect(9,47,302,62,0x8410);
  lcd.setTextSize(2);lcd.setTextColor(0xffff);lcd.setCursor(10,125);
  lcd.print(touchOK?"Touch 0x38 OK":"Touch 0x38 FALHA");
  delay(touchOK?1200:3200);
  lcd.fillScreen(0);
}
// Expand the 128x128 artwork in strips without a full 320x240 framebuffer.
template<class Canvas>
void largeFrame(const Canvas &canvas,const uint8_t *src,uint8_t *prev){
  static uint16_t strip[240*8];
  for(int y=0;y<240;y+=8){
    int first=y*128/240,end=(y+7)*128/240+1;
    if(prev && !memcmp(prev+128*first,src+128*first,(end-first)*128))continue;
    for(int row=0;row<8;row++){
      auto line=src+128*((y+row)*128/240);
      for(int x=0;x<240;x++)strip[row*240+x]=canvas.rgb(line[x*128/240]);
    }
    lcd.drawRGBBitmap(0,y,strip,240,8);
  }
  if(prev)memcpy(prev,src,128*128);
}
}
