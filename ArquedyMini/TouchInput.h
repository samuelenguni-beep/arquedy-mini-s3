#pragma once
#include "Core.h"
namespace arq {
struct Finger {
  Tick last=0, start=0;
  int x=0,y=0,dx=0,dy=0,context=0;
  bool down=false,ignore=false, automatic=true;
  int light=255, brightness=100, timeout=300;
  int pwm()const{return (brightness*255+50)/100;}
  void wake(Tick now){last=now;light=pwm();}
  void setSlider(int position){
    brightness=10+(position*90+136)/272;
  }
  enum Command { IDLE, LEFT, RIGHT, HOME, PALETTE, LONG_B, LONGER_B,
                 PREV, NEXT, ROW, TAB, SWIPE_LEFT, SWIPE_RIGHT };
  int rowOffset()const{return (y*128/240-18)/18-2;}
  int tabIndex()const{
    int col=x*128/240;
    return col<26?0:col<56?1:col<97?2:3;
  }
  Command sample(bool pressed,int px,int py,Tick now,int scene,bool menu,bool face){
    if(pressed){
      if(!down){
        ignore=ignore || light==0;
        x=px;y=py;dx=dy=0;start=now;context=scene;
      }
      down=true;wake(now);
      if(context!=scene)ignore=true;
      if(abs(px-x)>abs(dx))dx=px-x;
      if(abs(py-y)>abs(dy))dy=py-y;
      return IDLE;
    }
    if(!down){
      ignore=false;
      // light só diz se a tela está acesa (e com que brilho cheio). A descida gradual
      // e a subida ao acordar ficam em readFinger (Dimmer.h).
      if(!automatic)light=pwm();
      else if(light)light=now-last>=Tick(timeout)*1000?0:pwm();
      return IDLE;
    }
    if(now-last<18)return IDLE; // filter brief gaps in FT6336 reports
    down=false;
    bool cancel=ignore || scene!=context;
    ignore=false;
    if(cancel)return IDLE;
    Tick d=last-start;
    if(x<240 && menu && abs(dy)>=32 && abs(dy)>abs(dx))return dy<0?NEXT:PREV;
    if(x<240 && face && abs(dx)>=40 && abs(dx)>abs(dy))return dx<0?SWIPE_LEFT:SWIPE_RIGHT;
    if(abs(dx)>25 || abs(dy)>25)return IDLE;
    if(x>=240){
      if(y<60)return d>=900?HOME:LEFT;
      if(y>=180)return PALETTE;
      if(y>=120)return HOME;
    }else if(menu){
      int line=y*128/240;
      return line>=18 && line<108?ROW:IDLE;
    }else if(face && y*128/240>=115)return TAB;
    else if(!face && x<120)return d>=900?HOME:LEFT;
    return d>=3000?LONGER_B:d>=900?LONG_B:RIGHT;
  }
};
}
