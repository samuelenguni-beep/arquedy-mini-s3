#include "../Core.h"
#include <cassert>
#include <cstdio>
using namespace arq;
int main(){
  Keys k;
  assert(k.read(true,false,100)==NONE);
  assert(k.read(false,false,110)==NONE);
  assert(k.read(false,false,160)==NONE);
  auto press=[&](bool a,Tick t,Tick d,Event expected){
    assert(k.read(a,!a,t)==NONE);assert(k.read(a,!a,t+40)==NONE);
    assert(k.read(false,false,t+d)==NONE);assert(k.read(false,false,t+d+40)==expected);
  };
  press(true,200,100,A);press(false,400,100,B);
  press(true,600,950,BACK);press(false,1700,1000,HOLD);press(false,3000,3000,RESET);
  k.read(true,true,7000);k.read(true,true,7040);assert(k.read(true,true,9040)==BOTH);
  assert(k.read(true,true,9100)==NONE);k.read(false,false,9200);assert(k.read(false,false,9300)==NONE);
  Watch w;w.toggle(0xfffffff0);w.update(16);assert(w.total==32);assert(!w.clear());
  w.toggle(26);w.update(200);assert(w.total==42 && w.clear());
  w.toggle(300);w.update(1500300);assert(w.finished(1500000));assert(!w.finished(1500000));
  Pet p;Touch touch;
  for(int i=0;i<4;i++)touch.pet(p,200*i);
  assert(touch.pet(p,800)==ANNOYED && p.xp==2);
  assert(p.base(23,false,false)==SLEEPY && p.base(10,true,false)==FOCUSED);
  assert(p.base(10,false,true)==MUSIC);
  for(int i=0;i<1440;i++)p.minute(true,false);
  assert(p.energy==0 && p.joy==0);
  p.reward();assert(p.xp==27 && p.focus==1);
  Record a,b;assert(!newest(a,b));a.seq=1;a.crc=a.checksum();b.seq=2;b.crc=b.checksum();
  assert(newest(a,b)==&b);b.pet.xp++;assert(newest(a,b)==&a);
  Track t;uint8_t song[]={2,2,0,'S','o','m'},artist[]={2,0,1,'A'},play[]={0,1,0,'1',','};
  t.parse(song,sizeof song);t.parse(artist,sizeof artist);t.parse(play,sizeof play);
  assert(!strcmp(t.title,"Som") && !strcmp(t.artist,"A...") && t.playing);
  t.parse(song,1);assert(!strcmp(t.title,"Som"));
  puts("OK: botoes, debounce, combinacao, tempo, rollover, humor, XP, CRC, AMS");
}
