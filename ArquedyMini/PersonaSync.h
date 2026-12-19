#pragma once
#if defined(ARQ_LIFE_URL) && defined(ARQ_LIFE_TOKEN)
namespace letters {
Tick attempted=0;
bool success=false;
char payload[640],response[144];
uint32_t sendingId=0;
bool wants(Tick n){
  return persona.identity && persona.days[0].day && !strncmp(ARQ_LIFE_URL,"https://",8) &&
    strlen(ARQ_LIFE_TOKEN)>=32 && (!attempted || n-attempted>=(success?300000u:600000u));
}
void prepare(Tick n){
  attempted=n;sendingId=persona.identity;
  size_t used=snprintf(payload,sizeof payload,"%08lx\n",(unsigned long)sendingId);
  // Each line has at most 71 bytes. Send cumulative snapshots for idempotent retries.
  for(auto &d:persona.days){
    if(!d.day)continue;
    used+=snprintf(payload+used,sizeof payload-used,"%lu %u %u %u %u %u %u %u %u %u %u\n",
      (unsigned long)d.day,d.pats,d.focus,d.tasks,d.wins,d.slots[0],d.slots[1],
      d.slots[2],d.slots[3],d.slots[4],d.slots[5]);
  }
}
void accept(bool ok,Tick n){
  success=false;
  if(!ok || sendingId!=persona.identity)return;
  unsigned long day;int cpu,signal,offset=0;
  if(sscanf(response,"%lu|%d|%d|%n",&day,&cpu,&signal,&offset)!=3 || offset<1 ||
     day!=persona.days[0].day || cpu< -1 || cpu>100 || signal<0 || signal>1)return;
  const char *msg=response+offset;
  if(strlen(msg)>100)return;
  for(auto p=msg;*p;p++)if(*p<32 || *p>126)return;
  success=true;cloudCpu=cpu;cloudAt=n;cloudSignal=signal;
  if(*msg && persona.letters!=day){
    persona.letters=day;strcpy(persona.letter,msg);persona.unread=1;personaDirty=true;
  }
}
}
#endif
