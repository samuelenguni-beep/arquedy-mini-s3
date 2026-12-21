#pragma once
// One atomic NVS blob for reminders, history and the last accepted server command.
struct Agenda {
  static constexpr int capacity=12, retained=10;
  static constexpr uint32_t day=86400;
  struct Item {
    uint32_t due;
    char title[41];
    uint8_t tune;
    uint8_t priority=1,days=0,lead=0;
    uint32_t original=0;
    bool warned=false;
    uint32_t occurrence()const{return original?original:due;}
    bool valid()const{
      return due>=1700000000u && tune<=2 && title[0] && !title[40] &&
        priority<=2 && days<128 && lead<=120;
    }
  };
  struct Done {uint32_t at;char title[41];};
  Item items[capacity]{};
  Done history[retained]{};
  uint32_t revision=0,remote=0;
  int count=0,finished=0;

  static uint32_t date(uint32_t t){return (t-10800)/day;}
  static int weekday(uint32_t t){return (date(t)+4)%7;}
  static bool before(const Item &a,const Item &b){
    return a.due==b.due?a.priority>b.priority:a.due<b.due;
  }
  bool valid()const{
    if(count<0 || count>capacity || finished<0 || finished>retained)return false;
    for(int i=0;i<count;i++)
      if(!items[i].valid() || (i && before(items[i],items[i-1])))return false;
    for(int i=0;i<finished;i++)if(!history[i].at || history[i].title[40])return false;
    return true;
  }
  bool insert(Item item){
    if(count>=capacity || !item.valid())return false;
    if(!item.original){
      while(item.days && !(item.days&(1<<weekday(item.due)))){
        if(item.due>UINT32_MAX-day)return false;
        item.due+=day;
      }
      item.original=item.due;
    }
    int i=count++;
    while(i && before(item,items[i-1])){items[i]=items[i-1];--i;}
    items[i]=item;
    return true;
  }
  bool resolve(int i,bool later,time_t now){
    if(i<0 || i>=count || (later && (now<1700000000 || now>4294966995LL)))return false;
    Item item=items[i];
    --count;
    for(;i<count;i++)items[i]=items[i+1];
    items[count]={};
    if(later){
      item.due=uint32_t(now+300);item.warned=true;
      return insert(item);
    }
    if(!now)return true; // explicit deletion, including the series
    if(finished<retained)finished++;
    for(int k=finished-1;k>0;k--)history[k]=history[k-1];
    history[0].at=uint32_t(now);strcpy(history[0].title,item.title);
    if(item.days){
      uint64_t stamp=item.occurrence();
      do{stamp+=day;}while(stamp<=uint64_t(now) && stamp<=UINT32_MAX);
      if(stamp<=UINT32_MAX){
        item.due=uint32_t(stamp);item.original=0;item.warned=false;
        return insert(item);
      }
    }
    return true;
  }
  bool due(time_t now)const{return count && now>=items[0].due;}
  int early(time_t now)const{
    for(int i=0;i<count;i++){
      const auto &t=items[i];
      if(!t.warned && t.lead && now<t.due && now>=t.due-60u*t.lead)return i;
    }
    return -1;
  }
  int today(uint32_t now)const{
    int total=0;
    for(int i=0;i<count;i++)if(date(items[i].due)<=date(now))total++;
    return total;
  }
};
Agenda agenda;
// Single writer: UI loop, synchronous panel handlers and sync acceptance.
// Reuse one draft rather than nesting 1.2 KB copies on the loop task stack.
Agenda agendaDraft;
Agenda& editAgenda(){agendaDraft=agenda;return agendaDraft;}
bool agendaError=false,taskDue=false;
bool saveAgenda(Agenda &next){
  next.revision++;
  if(!nv || agendaError || !next.valid() ||
     memory.putBytes("agenda2",&next,sizeof next)!=sizeof next)return false;
  agenda=next;
  taskDue=agenda.due(time(nullptr));
  return true;
}
void loadAgenda(){
  if(!nv)return;
  if(memory.getBytesLength("agenda2")){
    if(memory.getBytesLength("agenda2")!=sizeof agenda ||
       memory.getBytes("agenda2",&agenda,sizeof agenda)!=sizeof agenda || !agenda.valid()){
      agenda=Agenda{};agendaError=true;
    }else if(memory.getBytesLength("agenda1"))memory.remove("agenda1"); // já migrada para agenda2
    return;
  }
  struct Legacy {
    struct Row{uint32_t due;char title[41];uint8_t tune;} rows[8];
    uint32_t revision;int count;
  } old{};
  if(!memory.getBytesLength("agenda1"))return;
  if(memory.getBytesLength("agenda1")!=sizeof old ||
     memory.getBytes("agenda1",&old,sizeof old)!=sizeof old || old.count<0 || old.count>8){
    agendaError=true;return;
  }
  Agenda &next=editAgenda();
  for(int i=0;i<old.count;i++){
    Agenda::Item t{};
    t.due=old.rows[i].due;t.tune=old.rows[i].tune;
    memcpy(t.title,old.rows[i].title,sizeof t.title);
    if(!next.insert(t)){agendaError=true;return;}
  }
  next.revision=old.revision;
  if(!saveAgenda(next))agendaError=true;
}
