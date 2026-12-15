#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
namespace arq {
using Tick=uint32_t;
enum Event { NONE, A, B, BACK, HOLD, RESET, BOTH };
struct Button {
  bool raw=false, down=false;
  Tick changed=0, since=0;
  bool sample(bool value, Tick now) {
    if(value!=raw){ raw=value; changed=now; }
    if(raw==down || now-changed<32) return false;
    down=raw;
    if(down) since=changed;
    return !down;
  }
};
struct Keys {
  Button a,b;
  bool chord=false, sent=false;
  Tick start=0;
  Event read(bool av,bool bv,Tick now){
    bool ra=a.sample(av,now), rb=b.sample(bv,now);
    if(a.down && b.down && !chord){ chord=true; sent=false; start=now; }
    if(chord){
      if(!a.down && !b.down) chord=false;
      if(a.down && b.down && !sent && now-start>=2000){sent=true;return BOTH;}
      return NONE;
    }
    if(ra) return a.changed-a.since>=900 ? BACK : A;
    if(rb){ Tick d=b.changed-b.since; return d>=3000?RESET:d>=900?HOLD:B; }
    return NONE;
  }
};
struct Watch {
  Tick total=0, last=0;
  bool running=false;
  void update(Tick now){
    if(running){
      Tick delta=now-last;
      total=delta>UINT32_MAX-total?UINT32_MAX:total+delta;
    }
    last=now;
  }
  void toggle(Tick now){ update(now); running=!running; }
  bool clear(){ if(running)return false; total=0; return true; }
  bool finished(Tick limit){
    if(!running || total<limit)return false;
    running=false;total=0;return true;
  }
};
enum Mood { DRY, SWEET, FUN, SLEEPY, HAPPY, ANNOYED, FOCUSED, MUSIC, CURIOUS, ASLEEP,SAD,BORED,LAUGH,WINK,SNEEZE,FLY,BUTTERFLY,CONFUSED,SURPRISE,YAWN,LOVE_EYES,PROUD,SHY,SWEAT,ANGRY,THINK,DREAM,STAR,MOOD_COUNT };
inline uint8_t plus(uint8_t x,int delta){
  int n=x+delta;return static_cast<uint8_t>(n>100?100:n<0?0:n);
}
struct Pet {
  uint32_t xp=0, focus=0, sets=0, minutes=0;
  uint8_t energy=80, joy=65, bond=10, palette=0;
  void minute(bool studying,bool sleeping){
    minutes++;
    if(minutes%3==0) energy=plus(energy,sleeping?3:studying?-2:1);
    if(minutes%12==0) joy=plus(joy,-1);
  }
  void reward(){ xp+=25; focus++; joy=plus(joy,8); }
  Mood base(int hour,bool studying,bool playing) const {
    if(studying)return FOCUSED;
    if(playing)return MUSIC;
    if((hour>=0 && (hour>=22 || hour<5)) || energy<18)return SLEEPY;
    if(joy<32)return CURIOUS;
    // Fases de 40 minutos. Afinidade favorece o carinho.
    unsigned phase=((minutes/40)*7+3)%10;
    if(phase<(bond>=50?3u:2u))return SWEET;
    return phase>=7?FUN:DRY;
  }
};
struct Touch {
  Tick last=0, rewardAt=0;
  unsigned count=0;
  bool rewarded=false;
  Mood pet(Pet &p,Tick now,bool award=true){
    count=now-last<1600?count+1:1; last=now;
    if(count>=5)return ANNOYED;
    if(!rewarded || now-rewardAt>=60000){
      rewarded=true;rewardAt=now;p.joy=plus(p.joy,4);p.bond=plus(p.bond,1);if(award)p.xp+=2;
    }
    return count>=3?FUN:HAPPY;
  }
};
struct Record {
  uint32_t magic=0x41525101, seq=0;
  Pet pet;
  uint32_t crc=0;
  uint32_t checksum() const {
    auto ptr=reinterpret_cast<const uint8_t*>(this);
    uint32_t c=~0u;
    for(size_t i=0;i<offsetof(Record,crc);i++){
      c^=ptr[i];
      for(int j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320u:0);
    }
    return ~c;
  }
  bool valid() const {return magic==0x41525101 && crc==checksum() && pet.palette<4;}
};
inline const Record* newest(const Record &a,const Record &b){
  if(!a.valid()) return b.valid()?&b:nullptr;
  return !b.valid() || int32_t(a.seq-b.seq)>0 ? &a:&b;
}
struct Track {
  char title[85]={},artist[85]={};
  bool playing=false;
  Tick stamp=0;
  uint32_t position=0,duration=0;
  int rate=0;
  uint32_t elapsed(Tick t)const{
    uint32_t pos=position+uint32_t(uint64_t(t-stamp)*rate/1000);
    return duration && pos>duration?duration:pos;
  }
  void parse(const uint8_t *d,size_t size,Tick now=0){
    if(size<3)return;
    if((d[0]==0 && d[1]==1) || (d[0]==2 && d[1]==3)){
      char tmp[64]={};memcpy(tmp,d+3,size-3>63?63:size-3);
      auto ms=[](const char *str)->uint32_t{double t=atof(str);return t>0 && t<864000?t*1000:0;};
      if(d[0]==2){duration=ms(tmp);return;}
      playing=tmp[0]=='1';stamp=now;
      char *speed=strchr(tmp,',');char *pos=speed?strchr(speed+1,','):nullptr;
      rate=playing && speed?int(ms(speed+1)):0;position=pos?ms(pos+1):0;return;
    }
    if(d[0]!=2 || (d[1]!=0 && d[1]!=2))return;
    char *s=d[1]==2?title:artist;
    size_t n=0;
    for(size_t i=3;i<size && n<80;i++){
      uint8_t ch=d[i];
      if(ch>=128 && ch<192)continue;
      s[n++]=ch>=32 && ch<127?char(ch):'?';
    }
    if((d[2]&1) || size>83){s[n++]='.';s[n++]='.';s[n++]='.';}
    s[n]=0;
  }
};
}


