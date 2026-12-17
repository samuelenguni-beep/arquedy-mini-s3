#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <ctime>
enum {WIFI_STA, WL_CONNECTED, INITR_144GREENTAB,INPUT_PULLUP};
static uint32_t timer=0;
uint32_t millis(){return timer;}
void delay(int){}
int digitalRead(int){return 1;}
void pinMode(int,int){}
int random(int a,int b){return (a+b)/2;}
void configTime(int,int,const char*,const char*){}
#ifdef _WIN32
tm* localtime_r(time_t *t,tm *a){localtime_s(a,t);return a;}
#endif
#include <map>
#include <vector>
#include <string>
int pixelsWritten=0;
struct Preferences {
 bool getBool(const char*,bool v){return v;}
 unsigned getUInt(const char*,unsigned v){return v;}
 unsigned char getUChar(const char*,unsigned char v){return v;}
 int putBool(const char*,bool){return 1;}
 int putUInt(const char*,unsigned){return 4;}
 int putUChar(const char*,unsigned char){return 1;}
 std::map<std::string,std::vector<char>> store;
 std::string fail;
 bool begin(const char*,bool){return true;}
 int getBytesLength(const char*k){return store[k].size();}
 int getBytes(const char*k,void*b,int n){if(store[k].size()!=n)return 0;memcpy(b,store[k].data(),n);return n;}
 bool remove(const char*k){return store.erase(k)>0;}
 int putBytes(const char*k,void*b,int n){if(k==fail)return 0;store[k].assign((char*)b,(char*)b+n);return n;}
};
struct Radio {void mode(int){}void setAutoReconnect(bool){}void begin(const char*, const char*){}int status(){return 2;}} WiFi;
struct Bus{void begin(int,int,int,int){}}SPI;
static std::string displayText;
struct GFXcanvas16{
 GFXcanvas16(int,int){}
 uint16_t* getBuffer(){static uint16_t a[16384];return a;}
 void setTextSize(int){}void setTextSize(int,int){}void setTextColor(int){}void setCursor(int,int){}void print(const char* s){displayText+=s;displayText+="\n";}
 void drawRoundRect(int,int,int,int,int,int){} void drawCircle(int,int,int,int){} void fillCircle(int,int,int,int){}void drawPixel(int,int,int){}void drawFastVLine(int,int,int,int){}
 void drawLine(int,int,int,int,int){}void fillRoundRect(int,int,int,int,int,int){}
 void fillTriangle(int,int,int,int,int,int,int){}void fillScreen(int){}void fillRect(int,int,int,int,int){}void setTextWrap(bool){}
};
struct GFXcanvas8:GFXcanvas16{
 GFXcanvas8(int w,int h):GFXcanvas16(w,h){}
 uint8_t* getBuffer()const{static uint8_t a[16384];return a;}
 virtual void drawPixel(int16_t x,int16_t y,uint16_t c){
   if(x>=0 && x<128 && y>=0 && y<128)getBuffer()[128*y+x]=c;
 }
 virtual void fillScreen(uint16_t c){memset(getBuffer(),c,16384);}
 virtual void drawFastHLine(int16_t x,int16_t y,int16_t w,uint16_t c){
   for(int i=0;i<w;i++)GFXcanvas8::drawPixel(x+i,y,c);
 }
 virtual void drawFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c){
   for(int i=0;i<h;i++)GFXcanvas8::drawPixel(x,y+i,c);
 }
};
uint16_t displayed[16384]={};
struct Adafruit_ST7735:GFXcanvas16{
 Adafruit_ST7735(int,int,int):GFXcanvas16(128,128){}
 void drawRGBBitmap(int x,int y,uint16_t* data,int w,int h){
   for(int j=0;j<h;j++)memcpy(displayed+128*(y+j)+x,data+j*w,w*sizeof(uint16_t));
   pixelsWritten+=w*h;
 }void initR(int){}void setRotation(int){}
};
unsigned micros(){return timer*1000;}
