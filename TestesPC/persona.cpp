#define ARQ_TEST_TOUCH
#define ARQ_LIFE_URL "https://example.invalid/v1/vida"
#define ARQ_LIFE_TOKEN "00000000000000000000000000000000"
#include "App.h"
#include <cassert>
namespace ui {
#include "PersonaSync.h"
}
using namespace ui;

void fingerAt(int x,int y,bool down,Tick elapsed=40){
  timer+=elapsed;simX=x;simY=y;simPressed=down;
  action(readFinger(timer),timer);
}
void tap(int x,int y){fingerAt(x,y,true);fingerAt(x,y,false);}
int main(){
  appBegin();timer=20000;hour=12;
  assert(persona.valid());
  auto id=persona.identity;
  persona.pat(true,false,false);personaDirty=true;
  memory.fail="mind2";assert(!savePersona() && personaError);
  memory.fail="";assert(savePersona() && persona.irritation);
  memory.store["mind2"][16]^=1;
  loadPersona();assert(persona.identity==id && !persona.irritation);
  for(int i=0;i<4;i++)persona.pat(true,false,false);
  assert(persona.emotion(DRY)==ANGRY);
  int angry=persona.irritation;persona.pat(false,true,true);
  assert(persona.irritation==angry-20);
  for(int i=0;i<30;i++)persona.minute(false);
  assert(!persona.irritation);
  persona.date(20101,1500);
  for(int i=0;i<5;i++)persona.study(21);
  assert(persona.trophies==1 && persona.best()==5);
  assert(!persona.date(20101,1500));
  persona.date(20102,1501);
  assert(!persona.points && persona.days[1].focus==5 && strstr(persona.letter,"20h"));
  tap(20,140);assert(visit==HOUSE);
  for(int i=0;i<4;i++){draw(timer);tap(50,90);}
  assert(!persona.room);tap(120,190);assert(visit==HOME_FACE);
  tap(120,142);assert(visit==PROFILE);draw(timer);tap(100,110);
  tap(200,142);assert(visit==MAIL && !persona.unread);draw(timer);tap(40,100);
  fingerAt(110,82,true);fingerAt(117,120,true,460);assert(portrait.tracking);
  fingerAt(117,120,false);assert(!portrait.tracking && reaction==SWEET);
  fingerAt(180,90,true);fingerAt(55,90,true,150);fingerAt(55,90,false);
  assert(tab==FOCUS_TAB);tab=PET_TAB;
  Stroke heart;heart.begin(112,84);
  heart.move(90,67);heart.move(80,94);heart.move(112,130);
  heart.move(148,94);heart.move(130,66);heart.move(112,84);
  assert(heart.finish(650)==LOVE_EYES);
  Stroke circle;circle.begin(120,50);circle.move(154,85);circle.move(120,120);
  circle.move(86,85);circle.move(120,50);assert(circle.finish(400)==CONFUSED);
  assert(letters::wants(timer));letters::prepare(timer);
  assert(strstr(letters::payload,"20101 1 5 0 0 0 0 0 0 0 5"));
  strcpy(letters::response,"20102|87|1|Boa tarde");letters::accept(true,timer);
  assert(persona.unread && cloudSignal && cloudCpu==87);
  persona.unread=0;letters::accept(true,timer);assert(!persona.unread);
  strcpy(letters::response,"20102|101|1|Invalid");letters::accept(true,timer);
  assert(!letters::success && !strcmp(persona.letter,"Boa tarde"));
  assert(!(HabitRule{AT_HOUR,24,0}.valid()));
  persona.rules[0]={CPU_HIGH,80,1};
  synced=true;duration=0;focus.running=true;personaTick(timer);
  assert(!persona.fired);focus.running=false;personaTick(timer+2000);
  assert(persona.fired==1 && reaction==SWEAT);
  persona.date(20109,1501);assert(persona.best()==-1 && !persona.fired);
  printf("OK: persona (%zu bytes), NVS, gestos, visitas, temporadas, sincronizacao e regras\n",sizeof persona);
}
