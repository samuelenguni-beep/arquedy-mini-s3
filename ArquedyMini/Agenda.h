#pragma once
// Included in ui. One independent NVS record, outside the legacy pet backup.
struct Agenda {
  static constexpr int capacity=8;
  struct Item {
    uint32_t due;
    char title[41];
    uint8_t tune;
  };
  Item items[capacity]{};
  uint32_t revision=0;
  int count=0;

  bool valid()const{
    if(count<0 || count>capacity)return false;
    for(int i=0;i<count;i++){
      const Item &t=items[i];
      if(t.due<1700000000u || t.tune>2 || !t.title[0] || t.title[40] ||
         (i && items[i-1].due>t.due))return false;
    }
    return true;
  }
  bool insert(Item item){
    if(count>=capacity)return false;
    int i=count++;
    while(i && items[i-1].due>item.due){items[i]=items[i-1];--i;}
    items[i]=item;
    return true;
  }
  bool resolve(int i,bool later,time_t now){
    if(i<0 || i>=count || (later && (now<1700000000 || now>4294966995LL)))return false;
    Item item=items[i];
    --count;
    for(;i<count;i++)items[i]=items[i+1];
    items[count]={};
    if(later){item.due=uint32_t(now+300);insert(item);}
    return true;
  }
  bool due(time_t now)const{return count && now>=items[0].due;}
};
Agenda agenda;
bool agendaError=false;
bool taskDue=false;
void loadAgenda(){
  if(!nv || !memory.getBytesLength("agenda1"))return;
  if(memory.getBytesLength("agenda1")!=sizeof agenda ||
     memory.getBytes("agenda1",&agenda,sizeof agenda)!=sizeof agenda || !agenda.valid()){
    agenda=Agenda{};agendaError=true;
  }
}
bool saveAgenda(Agenda &next){
  next.revision++;
  if(!nv || agendaError || !next.valid() ||
     memory.putBytes("agenda1",&next,sizeof next)!=sizeof next)return false;
  agenda=next;
  taskDue=agenda.due(time(nullptr));
  return true;
}
