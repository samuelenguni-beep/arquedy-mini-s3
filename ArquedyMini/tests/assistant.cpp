#include "../Assistant.h"
#include <cassert>
#include <cstdio>
using namespace arq;
int main(){
  Assistant a;
  assert(a.focusLimit()==1500000 && a.restLimit()==90000 && a.timerLimit()==300000);
  a.timer.toggle(100);
  a.tick(100100,false);a.timer.toggle(100100);
  a.tick(400100,false);assert(!a.pending);
  a.timer.toggle(400100);a.tick(600100,false);assert(a.first()==4);
  a.ack(true,600100);a.tick(900099,false);assert(!a.pending);
  a.tick(900100,false);assert(a.first()==4);a.ack(false,900100);
  for(int i=1;i<8;i++)a.mark(500*i);
  assert(a.lapCount==5 && a.lap[0]==3500 && a.lap[4]==1500);
  a.cfg.reminder=1;a.drink(1000);a.tick(1801000,false);assert(a.first()==3);
  a.ack(false,1801000);a.tick(3601000,true);assert(!a.pending);
  a.cfg.active=3;a.cfg.alarm[1]=420;
  a.date(123,420);assert(a.first()==0 && a.cfg.cups==1);
  a.ack(false,0);assert(a.first()==1);a.ack(false,0);
  a.date(123,420);assert(!a.pending);a.date(124,420);assert(a.cfg.cups==0 && a.pending==3);
  a.cfg.seq=1;a.cfg.checksum=a.cfg.sum();assert(a.cfg.valid());
  a.cfg.alarm[0]++;assert(!a.cfg.valid());
  printf("OK: voltas, pausas, alarmes simultaneos, adiar, agua, CRC, %zu bytes\n",sizeof(Settings));
}
