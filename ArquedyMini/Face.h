#pragma once
#include "Life.h"
#include <math.h>
namespace arq {
inline uint16_t tint(Mood m,int palette){
  if(palette)return palette==1?0x07ff:palette==2?0xac7f:0x47fa;
  switch(m){
    case SWEET:case SHY:case LOVE_EYES:return 0xfb78;
    case STAR:case FUN:case PROUD:case LAUGH:return 0xff25;
    case ASLEEP:case DREAM:case SAD:case SLEEPY:return 0x9499;
    case ANGRY:case ANNOYED:return 0xfaa6;
    case MUSIC:return 0xb4ff;
    case HAPPY:return 0x76fb;
    default:return 0x76fb;
  }
}
struct Portrait{
  bool tracking=false;
  int gazeX=0,gazeY=0;
  float x=0,y=0,openness[2]={1,1};
  int tx=0,ty=0;
  Tick blink=0,look=0,gap=3800,hold=2800;
  template<class Canvas> void paint(Canvas&g,Mood m,Tick n,Tick elapsed,const Life&life,int palette,uint32_t dice,int level){
    const int scale=life.size,w=12+4*scale,h=16+4*scale;
    const auto c=tint(m,palette);
    const bool nap=m==ASLEEP || m==DREAM;
    uint16_t mask=nap?0x18e5:0x21e9;
    g.fillRoundRect(23,16,82,54,18,mask);
    bool smile=m==HAPPY || m==FUN || m==LAUGH || m==PROUD;
    bool bug=m==FLY || m==BUTTERFLY;
    float wave=sinf(n*0.0025f);
    if(n-blink>=gap){blink=n;gap=2400+dice%4100;}
    if(n-look>=hold){look=n;hold=2100+(dice>>12)%4100;tx=int(dice%11)-5;ty=int((dice>>8)%7)-3;}
    int bx=64+int(sinf(elapsed*.002f)*46),by=26+int(8*cosf(elapsed*.004f));
    int dx=bug?(bx-64)/5:nap || m==FOCUSED?0:tx;
    int dy=bug?-6:nap?0:ty;
    if(tracking && !nap){dx=gazeX;dy=gazeY;}
    x+=(dx-x)*.22f;y+=(dy-y)*.22f;
    int cx=64+int(x),cy=39+int(y+wave*(nap?3:1.6f));
    if(m==MUSIC)cy+=int(4*sinf(.012f*n));
    if(m==LAUGH)cy+=int(3*sinf(.025f*n));
    if(m==SNEEZE && elapsed>700 && elapsed<1150){cy+=6;cx+=int(3*sinf(.09f*n));}
    auto line=[&](int a,int b,int d,int e,int col){g.drawLine(a,b,d,e,col);g.drawLine(a,b+1,d,e+1,col);};
    auto arc=[&](int a,int b,int radius,int bend){
      for(int k=-radius;k<=radius;k++)g.fillCircle(a+k,b+bend*(radius*radius-k*k)/(radius*radius),1,c);
    };
    auto heart=[&](int a,int b,int r){
      g.fillCircle(a-r,b,r,0xfb78);g.fillCircle(a+r,b,r,0xfb78);
      g.fillTriangle(a-r*2,b,a+r*2,b,a,b+3*r,0xfb78);
    };
    for(int i=0;i<2;i++){
      int s=i?1:-1,ex=cx+s*(16+scale),ey=cy;
      float factor=1;
      if(nap || (m==WINK && i) || (m==SNEEZE && elapsed>=700 && elapsed<1200))factor=.08f;
      else if(m==BORED || m==SLEEPY || m==YAWN)factor=.52f;
      else if(m==CURIOUS || m==CONFUSED){ey+=s*3;factor=i?.76f:1.04f;}
      else if(m==SURPRISE)factor=1.17f;
      else if(m==FOCUSED || m==THINK)factor=.72f;
      openness[i]+=(factor-openness[i])*.34f;
      float blinkScale=n-blink<160?fabsf(float(n-blink)-80)/80:1;
      int eh=3+int((h-3)*openness[i]*blinkScale);
      int left=ex-w/2,top=ey-eh/2;
      if(m==LOVE_EYES)heart(ex,ey-3,5);
      else if(m==STAR){line(ex-8,ey,ex+8,ey,c);line(ex,ey-9,ex,ey+9,c);line(ex-5,ey-5,ex+5,ey+5,c);line(ex-5,ey+5,ex+5,ey-5,c);}
      else if(nap || smile || (m==WINK && i))arc(ex,ey+2,w/2,nap?3:-4);
      else {
        g.fillRoundRect(left,top,w,eh,eh<w?eh/2:w/3,c);
        if(m==ANNOYED || m==ANGRY || m==FOCUSED || m==SAD)
          g.fillTriangle(left,top,left+w,top,ex+(m==SAD?s:-s)*w/2,top+eh/3,mask);
        if(m==ANGRY)line(ex-s*9,ey-11,ex+s*9,ey-15,c);
        if(m==CONFUSED && !i)line(ex-6,ey-14,ex+6,ey-16,c);
      }
      if(m==PROUD)line(ex-6,ey-12,ex+6,ey-14,c);
      if(m==FUN)g.fillCircle(ex+s*10,ey+10,2,0xfb78);
      if(m==SHY)line(ex-4,ey+13,ex+4,ey+13,0xfb38);
      if(m==SWEET || m==SHY)line(ex-4,ey+14,ex+4,ey+14,0xfb38);
      if(life.gear==1){g.drawRoundRect(ex-w/2-4,ey-13,w+8,26,6,0xbdf7);line(cx-8,cy,cx+8,cy,0xbdf7);}
      if(life.gear==4 || m==MUSIC)g.fillRoundRect(cx+s*38-3,cy-7,7,17,3,0xb4ff);
    }
    int my=cy+16;
    if(!nap){
    if(m==SURPRISE || m==YAWN || m==LAUGH || m==SNEEZE){
      int r=m==YAWN?5+int(2*sinf(.005f*elapsed)):6;
      g.fillCircle(cx,my,r,c);g.fillCircle(cx,my,r-2,mask);
    }else if(m==BORED || m==FOCUSED || m==THINK)line(cx-6,my,cx+6,my,c);
    else if(m==DRY){arc(cx,my,7,4);}
    else if(m==CONFUSED){line(cx-6,my+2,cx+6,my-2,c);}
    else arc(cx,my,smile?8:7,(m==ANNOYED || m==ANGRY || m==SAD)?-4:smile?5:4);
    }
    if(m==SAD || m==SWEAT)g.fillCircle(cx+32,cy+(m==SAD?14:-14)+int(n/80%11),3,0x453f);
    if(m==SWEET || m==DREAM)heart(cx+29,23+int(wave*3),3);
    if(m==ASLEEP){int b=22+int(wave*3);line(106,b,112,b,c);line(112,b,106,b+6,c);line(106,b+6,112,b+6,c);}
    if(m==THINK || m==SLEEPY)for(int j=0;j<=int(n/420%3);j++)g.fillCircle(89+6*j,24,1,c);
    if(bug){
      if(m==BUTTERFLY){int r=2+int(fabsf(sinf(n*.025f))*3);g.fillCircle(bx-r,by,r,0xfafa);g.fillCircle(bx+r,by,r,0xac7f);}
      g.fillCircle(bx,by,2,0xff42);g.drawPixel(bx-4,by-3,0xffff);g.drawPixel(bx+4,by-3,0xffff);
    }
    if(life.gear==2){g.fillTriangle(cx-12,17,cx-12,29,cx,23,0xfb78);g.fillTriangle(cx+12,17,cx+12,29,cx,23,0xfb78);}
    if(life.gear==3){for(int k=-1;k<=1;k++)g.fillTriangle(cx+8*k-5,29,cx+8*k+5,29,cx+8*k,17,0xff25);}
    if(level>=3 && !nap && !bug){g.drawPixel(cx-37,33,c);g.drawPixel(cx+37,33,c);}
    if(level>=5 && !nap && !bug){line(cx-40,30,cx-40,34,c);line(cx+40,30,cx+40,34,c);}
  }
};
}

