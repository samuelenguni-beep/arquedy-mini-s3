#include "App.h"
#include <cassert>
int main(){
  using namespace ui;appBegin();
  for(timer=0;timer<65000;timer+=40)appTick();
  assert(page==FACE);
  assert(tab==PET_TAB);
  // Exercise both states regardless of the time zone and wall clock of the runner.
  hour=23;
  displayText.clear();dashboard(timer,DRY,false,"");
  assert(displayText.find("Modo noturno")!=std::string::npos);
  assert(displayText.find("MEU PET")==std::string::npos);
  hour=12;
  const char *titles[]={"MEU PET","MODO FOCO","META DIARIA","MENU"};
  for(int i=0;i<4;i++){
    displayText.clear();
    dashboard(timer,DRY,false,"");
    assert(tab==i && displayText.find(titles[i])!=std::string::npos);
    assert((displayText.find("MODO FOCO")!=std::string::npos)==(tab==FOCUS_TAB));
    action(A,timer);
  }
  focus.running=true;
  displayText.clear();dashboard(timer,DRY,false,"");
  assert(displayText.find("EM FOCO")==std::string::npos);
  focus.running=false;
  action(A,timer);action(B,timer);assert(page==POMODORO);
  action(B,timer);assert(focus.running);
  action(B,timer);assert(!focus.running);
  action(BACK,timer);action(A,timer);action(B,timer);
  assert(page==STATUS && cursor==0);
  for(int i=1;i<=3;i++){action(A,timer);assert(cursor==i%3);}
  action(BACK,timer);action(A,timer);assert(tab==MENU_TAB);
  action(B,timer);assert(page==MENU);
  for(int i=0;i<COUNT && selected!=CHRONO;i++)action(A,timer);
  action(B,timer);assert(page==CHRONO);
  action(B,timer);action(BACK,timer);timer+=5000;appTick();assert(watch.total==5000);
  for(int i=0;i<COUNT;i++){page=Screen(i);draw(timer);}
  page=COUNTDOWN;action(A,timer);assert(cfg.minutes==6);
  action(B,timer);assert(assist.timer.running);
  action(BACK,timer);timer+=360000;appTick();assert(assist.first()==4);
  action(B,timer);assert(!assist.pending);
  page=WATER;action(B,timer);assert(cfg.cups==1);action(HOLD,timer);assert(!cfg.cups);
  page=ALARM;action(B,timer);action(A,timer);action(B,timer);action(A,timer);action(B,timer);
  assert(cfg.alarm[0]==481 && cfg.active==1);
  page=OPTIONS;cursor=0;action(B,timer);assert(cfg.work==2);
  puts("OK: fluxo offline 65s, menus, cronometro, timer em segundo plano, copos, ajuste de alarmes");
}
