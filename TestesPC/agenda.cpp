#include "App.h"
#include <cassert>
int main(){
  using namespace ui;
  appBegin();
  const uint32_t now=uint32_t(time(nullptr));
  Agenda next;
  assert(next.insert({now+60,"Amanha",0}));
  assert(next.insert({now,"Primeira",1}));
  assert(next.insert({now,"Segunda",2}));
  assert(!next.due(now-1) && next.due(now));
  assert(!next.resolve(-1,false,now) && !next.resolve(3,false,now));
  assert(saveAgenda(next) && taskDue && blocked(1));
  agenda={};loadAgenda();
  assert(agenda.count==3 && agenda.revision==1);
  displayText.clear();draw(1);
  assert(displayText.find("Primeira")!=std::string::npos);
  memory.fail="agenda2";action(B,2);
  assert(taskDue && agenda.count==3);
  memory.fail="";action(A,3);
  assert(taskDue && agenda.items[2].due>=now+300);
  assert(!strcmp(agenda.items[0].title,"Segunda"));
  action(B,4);assert(!taskDue && agenda.count==2);
  assert(agenda.items[1].tune==1);
  for(int i=2;i<Agenda::capacity;i++)assert(agenda.insert({now+45,"Teste",0}));
  assert(!agenda.insert({now,"Cheia",0}));
  agenda.items[0].tune=3;
  assert(!agenda.valid());
  assert(agenda.finished==1);
  Agenda series;
  Agenda::Item mon{1803308400,"Semanal",1};
  mon.days=2;mon.lead=15;mon.priority=2;
  assert(series.insert(mon));
  auto stamp=series.items[0].due;
  assert(Agenda::weekday(stamp)==1);
  assert(series.early(stamp-901)==-1 && series.early(stamp-900)==0);
  assert(series.resolve(0,true,stamp) && series.items[0].due==stamp+300);
  assert(series.resolve(0,false,stamp+300) && series.items[0].due==stamp+7*86400);
  assert(series.finished==1 && series.items[0].warned==false);
  Agenda::Item low{series.items[0].due,"Baixa",2};low.priority=0;
  assert(series.insert(low) && series.items[0].priority==2);
  assert(series.resolve(0,false,0) && series.count==1 && series.finished==1);
  puts("OK: agenda, fila, reinicio, falha NVS, adiar, concluir e limite");
}
