#pragma once
// Inside online. Share the feed worker slot. Only the UI reads or changes NVS.
#if defined(ARQ_AGENDA_URL) && defined(ARQ_AGENDA_TOKEN)
namespace cloud {
Tick attempted=0;
char payload[1536],response[128];
bool success=false;
bool wants(Tick n){
  return *ARQ_AGENDA_URL && strlen(ARQ_AGENDA_TOKEN)>=32 &&
    !strncmp(ARQ_AGENDA_URL,"https://",8) && !agendaError &&
    (!attempted || n-attempted>=(success?60000u:180000u));
}
void prepare(Tick n){
  attempted=n;
  size_t len=snprintf(payload,sizeof payload,"%lu\n",(unsigned long)agenda.remote);
  for(int i=0;i<agenda.count;i++){
    auto &t=agenda.items[i];
    len+=snprintf(payload+len,sizeof payload-len,"A|%lu|%s\n",(unsigned long)t.due,t.title);
  }
  for(int i=0;i<agenda.finished;i++){
    auto &t=agenda.history[i];
    len+=snprintf(payload+len,sizeof payload-len,"D|%lu|%s\n",(unsigned long)t.at,t.title);
  }
}
bool exchange(){
  return postSnapshot(ARQ_AGENDA_URL,"Bearer " ARQ_AGENDA_TOKEN,payload,response);
}
void accept(bool ok){
  success=ok;
  if(!ok || !strcmp(response,"0"))return;
  unsigned long id,due;
  unsigned tune,priority,days,lead;
  int offset=0;
  if(sscanf(response,"%lu|%lu|%u|%u|%u|%u|%n",&id,&due,&tune,&priority,&days,&lead,&offset)!=6 ||
     offset<=0 || strlen(response+offset)>40 || tune>2 || priority>2 || days>127 || lead>120){
    success=false;return;
  }
  if(id<=agenda.remote || agenda.count==Agenda::capacity)return;
  Agenda::Item item{};
  item.due=due;item.tune=tune;item.priority=priority;item.days=days;item.lead=lead;
  strcpy(item.title,response+offset);
  Agenda &next=editAgenda();next.remote=id;
  success=next.insert(item) && saveAgenda(next);
  if(success)attempted=millis()-55000u;
}
}
#endif
