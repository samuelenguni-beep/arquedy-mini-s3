#include "../Arcade.h"
#include <cassert>
#include <cstdio>
using namespace arq;
int main(){
  Arcade g;Plus p;Pet pet;uint32_t coins=0;p.date(20100);
  for(int j=0;j<8;j++){
    g.id=j;g.begin(0,0);
    switch(j){
      case 0:g.tick(1750,0,B);break;
      case 1:for(int len=2;len<=9;len++){
        uint32_t n=g.last+len*680;
        for(int k=0;k<len;k++)g.tick(n+k*120,0,A);
      }break;
      case 2:for(int i=0;i<12;i++)g.tick(g.last+g.wait,0,B);break;
      case 3:for(int i=0;i<3;i++)g.tick(100*i,2,B);break;
      case 4:for(int i=0;i<3;i++)g.tick(550+1100*i,0,B);break;
      case 5:for(int i=1;i<=120;i++)g.tick(i*100,1,g.x<43?B:NONE);break;
      case 6:for(int i=1;i<=24;i++)g.tick(i*300,1,i%2?A:B);break;
      case 7:for(int i=1;i<=6;i++)g.tick(i*1000,0,B);break;
    }
    assert(g.phase==Arcade::RESULT && g.won);
    assert(p.pay(g,pet,coins));assert(!p.pay(g,pet,coins));
  }
  assert(p.wins==8 && coins==16 && pet.xp==80);
  g.id=0;g.begin(10,5);g.tick(100,5,B);assert(!g.won);
  p.weekPoints=12;assert(p.weeklyBonus()==10 && !p.weeklyBonus());
  p.date(20101);assert(p.prizes==0 && p.history[1].play==8);
  p.finishWorkout(900,7);assert(p.sessions[0].sets==7);
  p.seq=3;p.crc=p.sum();assert(p.valid());p.sarcasm++;assert(!p.valid());
  Track t;uint8_t info[]={0,1,0,'1',',','1',',','1','2'};
  t.parse(info,sizeof info,2000);assert(t.elapsed(5000)==15000);
  printf("OK: 8 jogos, limite, semana, treino, AMS, CRC - %zu bytes\n",sizeof p);
}
