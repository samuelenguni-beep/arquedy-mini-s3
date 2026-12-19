#pragma once
// Inside ui. The main loop is the sole owner of these records.
Persona persona;
Stroke stroke;
Mood gestureMood=DRY;
bool personaDirty=false,personaError=false;
uint32_t personaWrites=0,slowestFrame=0,minHeap=UINT32_MAX;
int cloudCpu=-1;
bool cloudSignal=false;
Tick cloudAt=0;
unsigned awayHours=0;
Tick returnedAt=0;
enum Visit { HOME_FACE, HOUSE, MAIL, PROFILE };
Visit visit=HOME_FACE;

bool savePersona(){
  if(!personaDirty)return true;
  if(!nv)return false;
  Persona next=persona,check;
  next.seq++;
  next.crc=next.sum();
  const char *key=next.seq%2?"mind1":"mind2";
  personaError=memory.putBytes(key,&next,sizeof next)!=sizeof next ||
    memory.getBytes(key,&check,sizeof check)!=sizeof check || !check.valid() || check.seq!=next.seq;
  if(!personaError){persona=next;personaDirty=false;++personaWrites;}
  return !personaError;
}
void loadPersona(){
  Persona a,b;
  if(memory.getBytesLength("mind1")==sizeof a)memory.getBytes("mind1",&a,sizeof a);
  if(memory.getBytesLength("mind2")==sizeof b)memory.getBytes("mind2",&b,sizeof b);
  if(a.valid() || b.valid()){
    persona=a.valid() && (!b.valid() || int32_t(a.seq-b.seq)>0)?a:b;
    personaDirty=personaError=false;
  }else{
    persona={};
#ifdef ARDUINO_ARCH_ESP32
    persona.init(esp_random());
#else
    persona.init(dice());
#endif
    personaDirty=true;savePersona();
  }
}
