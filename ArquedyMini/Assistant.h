#pragma once
#include "Core.h"
namespace arq {
constexpr int workLengths[]={15,25,45,50};
constexpr int rests[]={30,45,60,90,120,180};
constexpr int waterHours[]={0,30,60,90,120};
struct Settings {
  uint32_t seq=0, day=0;
  uint16_t cups=0,alarm[3]={420,720,1260};
  uint8_t active=0,waterGoal=8,reminder=0,work=1,rest=3,minutes=5;
  uint16_t checksum=0;
  uint16_t sum() const{
    auto d=reinterpret_cast<const uint8_t*>(this);uint16_t v=0xffff;
    for(size_t i=0;i<offsetof(Settings,checksum);i++){
      v^=uint16_t(d[i])<<8;
      for(int k=0;k<8;k++)v=uint16_t((v<<1)^((v&0x8000)?0x1021:0));
    }
    return v;
  }
  bool valid()const{
    return seq && checksum==sum() && work<4 && rest<6 && reminder<5 && minutes>0 &&
      minutes<=120 && waterGoal>0 && waterGoal<=20 && active<8 && cups<=100 &&
      alarm[0]<1440 && alarm[1]<1440 && alarm[2]<1440;
  }
  bool calendar(uint32_t today){
    if(today<=day)return false;
    if(day)cups=0;
    day=today;return true;
  }
};
struct Assistant {
  Settings cfg;
  Watch timer;
  Tick lap[5]={},waterAt=0,snoozeAt=0;
  uint32_t lastAlarm[3]={};
  int lapCount=0, alarmSlot=0, edit=0, index=0;
  uint16_t draft=0;
  uint8_t pending=0,delayed=0;
  bool changed=false;
  Tick focusLimit()const{return workLengths[cfg.work]*60000u;}
  Tick restLimit()const{return rests[cfg.rest]*1000u;}
  Tick timerLimit()const{return cfg.minutes*60000u;}
  void mark(Tick elapsed){
    memmove(lap+1,lap,4*sizeof(Tick));lap[0]=elapsed;
    if(lapCount<5)lapCount++;
    index=0;
  }
  void drink(Tick n){
    if(cfg.cups<100)cfg.cups++;
    changed=true;waterAt=n;pending&=~8;delayed&=~8;
  }
  void date(uint32_t d,int minute){
    if(cfg.calendar(d))changed=true;
    for(int i=0;i<3;i++){
      if((cfg.active&(1<<i)) && cfg.alarm[i]==minute && lastAlarm[i]!=d){
        lastAlarm[i]=d;pending|=1<<i;
      }
    }
  }
  void tick(Tick n,bool sleep){
    timer.update(n);
    if(timer.finished(timerLimit()))pending|=16;
    if(delayed && n-snoozeAt>=300000){pending|=delayed;delayed=0;}
    if(sleep){waterAt=n;return;}
    if(cfg.reminder && cfg.cups<cfg.waterGoal && n-waterAt>=waterHours[cfg.reminder]*60000u){
      pending|=8;waterAt=n;
    }
  }
  int first()const{
    for(int i=0;i<5;i++)if(pending&(1<<i))return i;
    return -1;
  }
  void ack(bool later,Tick n){
    int id=first();if(id<0)return;
    pending&=~(1<<id);
    if(later){delayed|=1<<id;snoozeAt=n;}
    if(id==3)waterAt=n;
  }
};
}

