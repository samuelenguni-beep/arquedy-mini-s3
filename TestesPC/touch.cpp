#include <cassert>
#include <cstdio>
#include "TouchInput.h"
#include "FT6336.h"
using F=arq::Finger;
using arq::Tick;
int main(){
  int sx=0,sy=0;
  uint8_t packet[]={1,0x80,209,0x31,24}; // contact, track 3, portrait (209,280)
  assert(ft6336::decode(packet,sx,sy)==ft6336::DOWN && sx==280 && sy==30);
  packet[0]=0;assert(ft6336::decode(packet,sx,sy)==ft6336::UP);
  packet[0]=2;assert(ft6336::decode(packet,sx,sy)==ft6336::CANCEL);
  packet[0]=1;packet[2]=255;assert(ft6336::decode(packet,sx,sy)==ft6336::CANCEL);
  uint8_t edge[]={1,0,0,0,0};
  assert(ft6336::decode(edge,sx,sy)==ft6336::DOWN && sx==0 && sy==239);
  F f;
  f.timeout=120;
  auto feed=[&](bool pressed,Tick t,int x=160,int y=80,int scene=0){
    return f.sample(pressed,x,y,t,scene,scene==1,scene==0);
  };
  // light: acesa com o brilho cheio até o prazo; a descida gradual fica em readFinger.
  feed(false,59999);assert(f.light==255);
  feed(false,60000);assert(f.light==255);
  feed(false,119999);assert(f.light==255);
  feed(false,120000);assert(f.light==0);
  feed(true,121000);assert(f.light==255);
  feed(true,125000);assert(feed(false,125020)==F::IDLE);
  Tick t=126000;
  auto tap=[&](int x,int y,Tick d,int scene=0,int dy=0){
    feed(true,t,x,y,scene);
    feed(true,t+d,x,y+dy,scene);
    assert(feed(false,t+d+8,0,0,scene)==F::IDLE);
    t+=d+30;
    return feed(false,t,0,0,scene);
  };
  assert(tap(48,120,80)==F::RIGHT);
  assert(tap(48,120,900)==F::LONG_B);
  assert(tap(48,120,3000)==F::LONGER_B);
  assert(tap(260,30,90)==F::LEFT);
  assert(tap(260,90,2999)==F::LONG_B);
  assert(tap(260,90,3000)==F::LONGER_B);
  assert(tap(260,150,40)==F::HOME);
  assert(tap(260,210,40)==F::PALETTE);
  for(int row=0;row<5;row++){
    assert(tap(100,48+34*row,40,1)==F::ROW && f.rowOffset()==row-2);
  }
  const int tabs[]={20,75,140,210};
  for(int i=0;i<4;i++)assert(tap(tabs[i],226,40)==F::TAB && f.tabIndex()==i);
  assert(tap(100,210,40,1)==F::IDLE);
  feed(true,t,180,100);feed(true,t+100,65,105);
  assert(feed(false,t+130)==F::SWIPE_LEFT);t+=200;
  feed(true,t,50,100);feed(true,t+100,170,105);
  assert(feed(false,t+130)==F::SWIPE_RIGHT);t+=200;
  assert(tap(100,60,160,1,70)==F::PREV);
  assert(tap(100,130,160,1,-70)==F::NEXT);
  assert(tap(40,100,40,3)==F::LEFT);
  assert(tap(180,100,40,3)==F::RIGHT);
  feed(true,t,180,100);assert(feed(false,t+50,0,0,200)==F::IDLE);
  f.last=UINT32_MAX-100;feed(false,59900);assert(f.light==255);
  feed(false,119900);assert(f.light==0);
  f.automatic=false;feed(false,200000);assert(f.light==255);
  f.automatic=true;f.brightness=40;f.timeout=30;f.wake(100);
  assert(f.light==102);feed(false,15100);assert(f.light==102);
  feed(false,30100);assert(!f.light);
  f.wake(30200);assert(f.light==102);
  feed(false,45200);assert(f.light==102);
  puts("OK: gestos, menu, jogos, alerta durante toque, brilho, despertar e rollover");
}
