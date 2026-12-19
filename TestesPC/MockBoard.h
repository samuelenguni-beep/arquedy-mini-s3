#pragma once
#include "FT6336.h"
#include "TouchInput.h"
#include <atomic>
constexpr int HIGH=1;
void digitalWrite(int,int){}
int analogReadMilliVolts(int){return 1930;}
struct SimESP{int getFreeHeap(){return 100000;}} ESP;
namespace sound {
enum Cue{START,PAT,RING,CLICK,BLOOM,DROPS,JOY,MISS,RESTING,PURR,GIGGLE,WHIRL,GRUMBLE};
std::atomic<int> volume{60};
bool quiet=false,worker=true;
constexpr int amp=1;
void play(Cue){}
}
namespace ui {
arq::Finger finger;
bool touchOK=true,simPressed=false;
int simX,simY,applied=0;
uint16_t faceColor=0;
void boardBegin(){}
void rgb(int){}
void light(int v){applied=v;}
ft6336::Result point(int &x,int &y){x=simX;y=simY;return simPressed?ft6336::DOWN:ft6336::UP;}
struct SimLCD:Adafruit_ST7735{
 SimLCD():Adafruit_ST7735(0,0,0){}
 void drawFastHLine(int,int,int,int){}
 void fillTriangle(int,int,int,int,int,int,int){}
} lcd;
template<class T>void largeFrame(T&,uint8_t*,uint8_t*){}
}
