#pragma once
#include "Core.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>

namespace arq {
enum Trait { CURIOSITY, PATIENCE, SOCIAL, PLAYFUL, SENSITIVE, TRAITS };
enum Trigger { RULE_OFF, AT_HOUR, FRIDAY, TASKS_DONE, IDLE_HOURS, HEAT, SIGNAL, CPU_HIGH, VICTORY };
struct HabitRule {
  uint8_t trigger=0, threshold=0, effect=0;
  bool valid()const{
    constexpr int limits[]={0,23,23,12,24,60,1,100,1};
    return trigger<=VICTORY && effect<5 && threshold<=limits[trigger] &&
      (threshold || (trigger!=IDLE_HOURS && trigger!=TASKS_DONE && trigger!=CPU_HIGH));
  }
  bool matches(int hour,int weekday,int tasks,unsigned idle,int temp,bool signal,int cpu,bool win)const{
    switch(trigger){
      case AT_HOUR:return hour==threshold;
      case FRIDAY:return weekday==5 && hour>=threshold;
      case TASKS_DONE:return tasks>=threshold;
      case IDLE_HOURS:return idle>=threshold;
      case HEAT:return temp>=threshold;
      case SIGNAL:return signal;
      case CPU_HIGH:return cpu>=threshold;
      case VICTORY:return win;
      default:return false;
    }
  }
};
struct PersonaDay {
  uint32_t day=0;
  uint16_t pats=0,focus=0,tasks=0,wins=0,slots[6]={};
};
struct Persona {
  uint32_t version=0x41525001,seq=0,identity=0,letters=0,season=0;
  uint16_t trophies=0,points=0;
  uint8_t dna[TRAITS]={},traits[TRAITS]={};
  uint8_t irritation=0,affinity=50,boredom=0,fired=0,unread=0,room=0;
  HabitRule rules[4]{};
  PersonaDay days[7]{};
  char letter[101]={};
  uint32_t crc=0;
  uint32_t sum()const{
    auto p=reinterpret_cast<const uint8_t*>(this);
    uint32_t h=2166136261u;
    for(size_t i=0;i<offsetof(Persona,crc);i++)h=(h^p[i])*16777619u;
    return h;
  }
  bool valid()const{
    if(version!=0x41525001 || !identity || crc!=sum() || irritation>100 || affinity>100 ||
       boredom>100 || unread>1 || room>3 || letter[100])return false;
    for(int i=0;i<TRAITS;i++)if(dna[i]>100 || traits[i]>100)return false;
    for(auto &r:rules)if(!r.valid())return false;
    for(char c:letter)if(c && (c<32 || c>126))return false;
    return true;
  }
  void init(uint32_t x){
    identity=x?x:1;
    x=identity;
    for(int i=0;i<TRAITS;i++){
      x=x*1664525u+1013904223u;
      traits[i]=dna[i]=25+(x>>16)%51;
    }
  }
  static uint8_t bound(int n){return n<0?0:n>100?100:n;}
  static void advance(uint16_t& x){if(x<65535)++x;}
  void change(Trait t,int by){
    int next=bound(traits[t]+by);
    if(next<=dna[t]+25 && next+25>=dna[t])traits[t]=next;
  }
  void pat(bool annoyed,bool gentle,bool reward){
    boredom=0;
    irritation=bound(irritation+(annoyed?18+traits[SENSITIVE]/5:gentle?-20:-6));
    affinity=bound(affinity+(annoyed?-3:gentle?5:2));
    if(!reward)return;
    advance(days[0].pats);
    if(days[0].pats%5==0)change(SOCIAL,annoyed?-1:1);
    if(gentle)change(SENSITIVE,-1);
  }
  void minute(bool busy){
    irritation=bound(irritation-4-traits[PATIENCE]/10);
    boredom=busy?0:bound(boredom+1+traits[PLAYFUL]/40);
    if(affinity!=50)affinity+=affinity>50?-1:1;
  }
  Mood emotion(Mood base)const{
    if(irritation>=65)return ANGRY;
    if(irritation>=32)return ANNOYED;
    if(irritation>=16)return CONFUSED;
    if(affinity>90-traits[SOCIAL]/4)return LOVE_EYES;
    if(boredom>85-traits[CURIOSITY]/3)return CURIOUS;
    return base;
  }
  void score(unsigned amount){
    if(!season)return;
    points=points+amount>999?999:points+amount;
    if(points>=15)trophies|=1u<<(season%12);
  }
  void study(int hour){
    advance(days[0].focus);
    if(hour>=0 && hour<24)advance(days[0].slots[hour/4]);
    change(PATIENCE,1);score(3);
  }
  int best()const{
    int top=2,slot=-1;
    for(int i=0;i<6;i++){
      int count=0;
      for(auto &d:days)count+=d.slots[i];
      if(count>top){top=count;slot=i;}
    }
    return slot;
  }
  bool date(uint32_t today,unsigned month){
    if(!today || days[0].day==today)return false;
    if(days[0].day){
      for(int i=6;i>0;--i){
        days[i]=days[i-1];
        if(today-days[i].day>=7)days[i]={};
      }
      days[0]={};
    }
    days[0].day=today;fired=0;
    if(season!=month){season=month;points=0;}
    int slot=best();
    if(slot>=0)snprintf(letter,sizeof letter,"Voce costuma concluir focos entre %02dh e %02dh. Reservamos esse horario?",slot*4,4+slot*4);
    else if(days[1].day)snprintf(letter,sizeof letter,"No ultimo dia ativo: %u focos, %u tarefas e %u vitorias. Vamos juntos?",days[1].focus,days[1].tasks,days[1].wins);
    else strcpy(letter,"Bem-vindo! Focos, tarefas e vitorias fazem nosso jardim crescer.");
    unread=1;return true;
  }
};
static_assert(sizeof(Persona)<512,"Keep a bounded NVS record");

// Recognize short strokes within the face. A straight horizontal swipe stays navigation.
struct Stroke {
  int x=0,y=0,x0=0,y0=0,path=0,turns=0,sign=0;
  int left=0,right=0,top=0,bottom=0,notch=0,tip=0;
  bool active=false;
  void begin(int px,int py){
    *this={};active=true;x=x0=left=right=tip=px;y=y0=top=bottom=notch=py;
  }
  void move(int px,int py){
    if(!active)return;
    int dx=px-x,dy=py-y;
    if(abs(dx)+abs(dy)<4)return;
    path+=abs(dx)+abs(dy);
    if(abs(dx)>=4){
      if(sign && sign!=(dx>0?1:-1))++turns;
      sign=dx>0?1:-1;
    }
    if(px<left)left=px;
    if(px>right)right=px;
    if(py<top)top=py;
    if(py>bottom){bottom=py;tip=px;}
    if(abs(px-x0)<6 && py<notch)notch=py;
    x=px;y=py;
  }
  Mood finish(Tick elapsed)const{
    if(!active || elapsed<90 || elapsed>2500 || path<24)return DRY;
    int w=right-left,h=bottom-top;
    if(w>=32 && h>=26 && abs(x-x0)+abs(y-y0)<23 && path>=w+h+30){
      if(y0-top>=8 && bottom-y0>=14 && abs(tip-x0)<14 &&
         x0-left>=12 && right-x0>=12 && notch>=top+6)return LOVE_EYES;
      return CONFUSED;
    }
    if(turns>=3 && path>=65 && w<65)return LAUGH;
    if(w>=40 && w>h)return DRY;
    return elapsed>=380 && path*3<int(elapsed)?SWEET:FUN;
  }
};
}
