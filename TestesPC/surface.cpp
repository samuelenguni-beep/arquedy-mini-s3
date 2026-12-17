#define ARQ_TEST_TOUCH
#include "App.h"
#include <cassert>
using namespace ui;

void gesture(int x,int y,int dx=0,int dy=0){
  for(int i=0;i<3;i++){
    timer+=40;
    simPressed=i<2;simX=x+(i?dx:0);simY=y+(i?dy:0);
    action(readFinger(timer),timer);
    draw(timer);
  }
}
int main(){
  appBegin();
  static bool seen[COUNT]={};
  for(auto k:shortcuts){assert(!seen[k]);seen[k]=true;}
  for(int i=CLOCK;i<COUNT;i++)assert(seen[i]);
  gesture(201,226);
  assert(page==MENU);
  gesture(158,120,-80,0);assert(grid==1);
  gesture(30,220);assert(grid==0);
  gesture(200,58);assert(page==DISPLAY_PREFS);
  gesture(85,62,210,0);assert(finger.brightness==100);
  gesture(90,60,-75,0);assert(finger.brightness==10);
  gesture(75,104,-60,0);assert(vol==0);
  gesture(170,155);assert(theme==1);
  gesture(278,20);assert(page==FACE);
  gesture(92,15,0,92);assert(overlay==INBOX);
  gesture(25,211);assert(historyView);
  gesture(162,215);assert(overlay==SETTINGS);
  gesture(280,20);assert(overlay==CLOSED);
  gesture(202,224);gesture(22,58);assert(page==TASK_LIST);
  gesture(260,150);assert(page==FACE);
  finger.light=0;
  gesture(210,225);assert(page==FACE && finger.light==26);
  timer+=181000;surfaceTick(timer);assert(overlay==SAVER);
  taskDue=true;surfaceTick(timer);assert(surfaceMode()==0);
  puts("OK: menu completo, gestos, temas, sliders, central, repouso e alerta");
}
