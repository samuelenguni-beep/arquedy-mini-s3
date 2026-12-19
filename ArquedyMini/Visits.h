#pragma once
// Inside ui, after topBar and outsideTemp.
const char* stageName(){
  unsigned level=1+pet.xp/100;
  return level<=10?"Bebe":level<=25?"Jovem":level<=50?"Explorador":
         level<=100?"Adulto":level<=200?"Sabio":"Lendario";
}
void house(Tick n){
  const char *names[]={"Jardim","Quarto","Estudio","Sala de jogos"};
  bool night=hour>=19 || (hour>=0 && hour<6);
  uint16_t sky=night?0x1149:0x453f;
  g.fillRoundRect(4,17,120,68,6,persona.room?cardBlue:sky);
  g.fillRoundRect(11,22,36,28,3,sky);
  g.fillCircle(23,32,6,night?white:gold);
  if(night)g.fillCircle(26,30,5,sky);
  g.fillRect(4,77,120,9,persona.room?0x8346:0x460c);
  if(!persona.room){
    for(int i=0;i<5;i++){
      int h=4+int(persona.points>15?15:persona.points);
      int x=12+i*25;
      g.drawFastVLine(x,77-h,h,0x460c);
      if(persona.points>=3*i+1)g.fillCircle(x,77-h,3,i%2?gold:0xfb78);
    }
#if ARQ_WEB
    const auto &w=online::cache[feeds::WEATHER];
    if(w.valid && w.data.rain && n-w.at<1800000)
      for(int i=0;i<12;i++)g.drawFastVLine(10+i*9,22+(i*13+n/70)%48,4,white);
#endif
  }else if(persona.room==1){
    g.fillRoundRect(8,57,50,19,3,0xac7f);g.fillRoundRect(10,53,20,8,3,white);
    g.fillRect(92,48,3,29,gold);g.fillRoundRect(84,40,19,12,4,0xfb78);
  }else if(persona.room==2){
    g.fillRect(67,56,48,4,gold);
    for(int x:{70,109})g.fillRect(x,60,3,17,gold);
    g.fillRoundRect(76,34,30,21,2,navy);labelAt(81,40,"</>",cyan);
  }else{
    g.fillRoundRect(81,28,28,49,3,0x781f);g.fillRect(84,32,22,23,navy);
    g.fillCircle(90+(n/220)%12,43,3,gold);g.fillCircle(89,62,3,white);
    g.fillCircle(102,62,2,cyan);
  }
  int x=persona.room==1?62:persona.room?45:56+int(12*sinf(n*.002f));
  int y=62+int(2*sinf(n*.004f));
  int r=pet.xp>=20000?15:pet.xp>=10000?14:pet.xp>=5000?13:
        pet.xp>=2500?12:pet.xp>=1000?11:10;
  g.fillRoundRect(x-r,y-r,2*r,2*r,6,navy);
  for(int i:{-4,4})g.fillRoundRect(x+i-1,y-4,3,night?2:7,1,cyan);
  if(pet.xp>=2500)g.drawFastVLine(x,y-r-6,6,cyan);
  if(persona.trophies || pet.xp>=2500)g.fillCircle(x,y-r-6,3,gold);
  if(pet.xp>=10000)for(int i:{-1,1})g.fillRoundRect(x+i*r-2,y-4,5,10,2,gold);
  textLine(names[persona.room],90,cyan);
  textLine("Toque para mudar",101,muted);
}
void showVisit(Tick n){
  topBar(n);
  if(visit==HOUSE)house(n);
  if(visit==PROFILE){
    textLine(stageName(),18,gold);
    const char *names[]={"Curiosidade","Paciencia","Social","Brincadeira","Sensibilidade"};
    char b[26];
    for(int i=0;i<TRAITS;i++){
      snprintf(b,sizeof b,"%-13s %3u",names[i],persona.traits[i]);textLine(b,32+i*11,white);
    }
    snprintf(b,sizeof b,"Mes %u/15 pts",persona.points);textLine(b,94,cyan);
  }
  if(visit==MAIL){
    textLine("Carta do dia",18,gold);
    const char *s=persona.letter[0]?persona.letter:"Confira o relogio para receber cartas.";
    for(int y=32;*s && y<108;y+=11){
      int len=strlen(s);if(len>20){
        len=20;while(len>14 && s[len]!=' ')--len;
        if(s[len]!=' ')len=20;
      }
      char b[21]={};memcpy(b,s,len);textLine(b,y,white);s+=len;while(*s==' ')s++;
    }
  }
  textLine("Voltar ao pet",116,cyan);
}
bool wonToday(Tick n){
#if ARQ_WEB
  const auto &s=online::cache[feeds::RESULTS];
  if(!s.valid || !s.data.count || n-s.at>3600000)return false;
  const auto &v=s.data.list[0];
  if(strncmp(dateText,v.detail,10))return false;
  char a[12],b[12];int x,y;
  if(sscanf(v.title,"%11s %d-%d %11s",a,&x,&y)!=4)return false;
  return (!strcmp(a,"SAO") && x>y) || (!strcmp(b,"SAO") && y>x);
#else
  return false;
#endif
}
// The toy is entirely procedural. Each bounce uses a parabolic arc.
void playBall(Tick n,Mood &m,int &x,int &y){
  if(n-lastInput<6000 || persona.irritation>30 || portrait.tracking || extra.portable)return;
  unsigned interval=75000-persona.traits[PLAYFUL]*440;
  unsigned t=(n-lastInput-6000)%interval;
  if(t>=4200)return;
  float phase=(t%700)/700.f;
  x=8+int((t<2100?t:4200-t)*112/2100);
  y=63-int(4*phase*(1-phase)*(38-3*(t/700)));
  m=t>3650?LAUGH:CURIOUS;
  portrait.tracking=true;portrait.gazeX=(x-64)/7;portrait.gazeY=(y-39)/6;
}
void personaTick(Tick n){
  static Tick last=0;
  if(n-last<1000 || !synced || page!=FACE || tab!=PET_TAB || visit!=HOME_FACE ||
     life.sleeping(hour) || taskDue || assist.pending || phone::pin>=0 || clearing ||
     focus.running || rest.running || n-noticed<duration || n<10000)return;
#if ARQ_TOUCH
  if(surfaceMode() || !finger.light || finger.down)return;
#endif
  last=n;
  int temp=-127;outsideTemp(temp,n);
  unsigned idle=(n-lastInput)/3600000;
  if(n-returnedAt<30000 && awayHours>idle)idle=awayHours;
  bool fresh=cloudAt && n-cloudAt<900000;
  for(int i=0;i<4;i++){
    auto &r=persona.rules[i];
    if(!r.trigger || (persona.fired&(1<<i)))continue;
    if(!r.matches(hour,weekdayIndex,persona.days[0].tasks,idle,
                  temp,fresh && cloudSignal,fresh?cloudCpu:-1,wonToday(n)))continue;
    const Mood moods[]={STAR,SWEAT,SLEEPY,LAUGH,LOVE_EYES};
    const char *texts[]={"","Hora combinada!","Sextou!","Meta de tarefas!","Estou por aqui!",
                          "Calor la fora!","Sinal MQTT","CPU da VPS alta","Tricolor venceu!"};
    notice(texts[r.trigger],moods[r.effect],n,5200);
    persona.fired|=1<<i;personaDirty=true;
#if ARQ_TOUCH
    if(r.effect==0 || r.effect==3)sound::play(sound::JOY);
#endif
    break;
  }
}
