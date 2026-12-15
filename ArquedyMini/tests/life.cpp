#include "../Life.h"
#include "../Face.h"
#include <cassert>
#include <cstdio>
using namespace arq;
int main(){
  Record a,b;
  a.pet.xp=390;a.pet.focus=7;a.pet.palette=3;a.pet.sets=8;a.seq=123;a.crc=a.checksum();
  Save s;
  assert(migrate(s,a,b) && s.pet.xp==390 && s.pet.focus==7 && s.pet.sets==8 && s.pet.palette==3);
  auto &l=s.life;auto &p=s.pet;
  assert(!l.calendar(0) && !l.mission(p,1));
  assert(l.calendar(20100) && l.streak==1 && l.age()==1);
  assert(!l.calendar(20100) && !l.calendar(20099));
  for(int i=0;i<3;i++){p.xp+=2;l.pat(p,true,false);}
  assert(l.done==1 && p.xp==406);
  for(int i=0;i<6;i++)l.gym(p);
  assert(l.done==3 && p.xp==416 && p.sets==14);
  l.study(p);assert(l.done==7 && p.xp==451 && p.focus==8);
  assert(!l.mission(p,1));assert(l.badgesFor(p));assert(!l.badgesFor(p));
  auto coins=l.coins;assert(l.equip(1) && l.coins==coins-4);assert(l.equip(1) && l.coins==coins-4);
  assert(!l.equip(5));assert(!l.equip(-1));
  assert(l.calendar(20101) && l.streak==2 && !l.done);
  assert(l.calendar(20103) && l.streak==1 && l.age()==4);
  assert(l.mood(p,23,false,false)==ASLEEP && l.mood(p,12,true,false)==FOCUSED);
  assert(l.mood(p,10,false,true)==MUSIC);
  assert(strcmp(l.say(DRY,10),l.say(DRY,10))!=0);
  for(int i=0;i<30;i++){l.entry(i%2?HI:LOVE);l.minute(p,false,false,i);}
  assert(l.count==8 && l.boredom==60);
  s.seq=5;s.crc=s.checksum();Save t=s;t.seq++;t.crc=t.checksum();assert(latest(t,s)==&t);
  t.life.coins++;assert(latest(t,s)==&s);
  Acting anim;assert(anim.run(ASLEEP,16000,1)==DREAM);
  printf("OK: migracao, calendario, recompensas, loja, humor, diario, CRC. Registro %zu bytes\n",sizeof s);
}
