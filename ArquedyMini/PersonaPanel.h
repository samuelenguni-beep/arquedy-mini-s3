#pragma once
void personaPanel(){
  if(!guard())return;
  if(http.hasArg("write")){
    HabitRule proposed[4];
    for(int i=0;i<4;i++){
      int t=number("t"+String(i),0,VICTORY),v=number("v"+String(i),0,100),e=number("e"+String(i),0,4);
      proposed[i].trigger=uint8_t(t);
      proposed[i].threshold=uint8_t(v);
      proposed[i].effect=uint8_t(e);
      if(t<0 || v<0 || e<0 || !proposed[i].valid()){reply(400,"Confira a regra "+String(i+1));return;}
    }
    auto old=persona;
    for(int i=0;i<4;i++){
      if(memcmp(&proposed[i],&persona.rules[i],sizeof(HabitRule)))persona.fired&=~(1<<i);
      persona.rules[i]=proposed[i];
    }
    personaDirty=true;
    if(!savePersona()){persona=old;reply(500,"Erro ao salvar");return;}
    reply(200,"Regras salvas");return;
  }
  String s="{\"traits\":[";
  for(int i=0;i<TRAITS;i++){
    if(i)s+=",";
    s+="["+String(persona.dna[i])+","+String(persona.traits[i])+"]";
  }
  s+="],\"rules\":[";
  for(int i=0;i<4;i++){
    auto &r=persona.rules[i];
    if(i)s+=",";
    s+="["+String(r.trigger)+","+String(r.threshold)+","+String(r.effect)+"]";
  }
  s+="],\"letter\":"+quote(persona.letter);
  s+=",\"stats\":["+String(persona.irritation)+","+String(persona.affinity)+","+String(persona.boredom)+
     ","+String(persona.points)+","+String(persona.trophies)+","+String(persona.best())+"]";
  s+=",\"health\":["+String(minHeap==UINT32_MAX?0:minHeap)+","+String(slowestFrame)+","+
     String(personaWrites)+","+String(int(personaError))+","+String(cloudAt?int((millis()-cloudAt)/1000):-1)+"]}";
  reply(200,s);
}
