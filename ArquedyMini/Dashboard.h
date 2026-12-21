#pragma once
// Included inside ui. Reads existing state only, including the published weather cache.
constexpr uint16_t navy=0x10c5,cardBlue=0x21a9,activeBlue=0x334d;
void labelAt(int x,int y,const char *s,uint16_t c){
  g.setTextSize(1);g.setTextColor(c);g.setCursor(x,y);g.print(s);
}
void clockString(char *s){
  if(hour<0)strcpy(s,"--:--");
  else snprintf(s,6,"%02d:%02d",hour,minuteOfHour);
}
bool outsideTemp(int &value,Tick n){
#if ARQ_WEB
  const auto &slot=online::cache[feeds::WEATHER];
  if(slot.valid && slot.data.count && n-slot.at<1800000u){
    char *end=nullptr;
    float t=strtof(slot.data.list[0].title,&end);
    if(end!=slot.data.list[0].title && !strncmp(end," C",2) && t>=-90 && t<=65){
      value=int(roundf(t));return true;
    }
  }
#endif
  return false;
}
void topBar(Tick n){
  char b[12];clockString(b);labelAt(4,4,b,white);
  int t=0;
  if(outsideTemp(t,n))snprintf(b,sizeof b,"%d",t);
  else strcpy(b,"--");
  labelAt(99-6*int(strlen(b)),4,b,muted);
  g.drawCircle(101,5,1,muted);labelAt(105,4,"C",muted);
  if(wifi){
    for(int k=-4;k<=4;k++){
      g.drawPixel(119+k,4+abs(k)/2,cyan);
      if(abs(k)<=2)g.drawPixel(119+k,7+abs(k)/2,cyan);
    }
    g.drawPixel(119,10,cyan);
  }else g.drawLine(117,9,122,4,muted);
  // Bateria: contorno e carga; cheia em ciano na tomada, dourada fraca, rosa no fim.
  if(battery.valid&&battery.source!=Battery::NO_CELL){
    const uint16_t c=battery.external()?cyan:battery.critical(n)?pink:battery.low()?gold:white;
    g.fillRect(44,3,12,1,c);g.fillRect(44,9,12,1,c);g.fillRect(44,3,1,7,c);g.fillRect(55,3,1,7,c);g.fillRect(56,5,2,3,c);
    const int w=battery.external()?10:(battery.percent()*10+50)/100;
    if(w>0)g.fillRect(45,4,w,5,c);
  }
  if(phone::secure){
    g.drawFastVLine(69,3,9,0x8dff);
    for(int s=-1;s<=1;s+=2){
      g.drawLine(69,7+s*4,72,7+s*2,0x8dff);
      g.drawLine(72,7+s*2,66,7-s*2,0x8dff);
    }
  }
}
void tabs(){
  const char *names[]={"PET","FOCO","STATUS","MENU"};
  const int edges[]={1,26,56,97,128};
  for(int i=0;i<4;i++){
    int w=edges[i+1]-edges[i]-1;
    g.fillRoundRect(edges[i],115,w,13,3,tab==i?activeBlue:cardBlue);
    labelAt(edges[i]+(w+1-6*int(strlen(names[i])))/2,118,names[i],tab==i?white:muted);
  }
}
void countdownBar(int y){
  bool pause=pauseClock.running;
  Tick limit=pause?breakLimit:assist.focusLimit();
  Tick elapsed=pause?pauseClock.total:focus.total;
  Tick left=elapsed>=limit?0:limit-elapsed;
  unsigned sec=(left+999)/1000;
  char b[16];snprintf(b,sizeof b,"%02u:%02u",sec/60,sec%60);
  textLine(b,y,pause?gold:white,2);
  g.fillRoundRect(8,y+17,112,3,1,cardBlue);
  int w=limit?int(uint64_t(left)*112/limit):0;
  if(w)g.fillRect(8,y+17,w,3,pause?gold:cyan);
}
#include "Visits.h"
void dashboard(Tick n,Mood m,bool note,const char *song){
  if(visit!=HOME_FACE && tab==PET_TAB && !note){showVisit(n);return;}
  bool pause=pauseClock.running;
  bool night=tab==PET_TAB && life.sleeping(hour) && !focus.running && !pause && !*song && !rest.running && !note;
  if(night)g.fillScreen(0x0022);
  topBar(n);
  bool following=portrait.tracking;
  bool toy=tab==PET_TAB && !night && !note && !pause && !focus.running && !rest.running &&
           !assist.timer.running && !*song && m!=SLEEPY && m!=ASLEEP;
  int ballX=-1,ballY=0;
  if(toy)playBall(n,m,ballX,ballY);
  eyes(night?ASLEEP:pause&&!note?HAPPY:m,n);accent(extra.style);
  portrait.tracking=following;
  if(ballX>=0){g.fillCircle(ballX,ballY,4,gold);g.fillCircle(ballX-1,ballY-1,1,white);}
  if(night){
    textLine("Modo noturno",78,0x9499);
    textLine("Toque no rosto",97,muted);
  }else if(tab==PET_TAB){
    char b[36];
    labelAt(6,73,"Casa",cyan);textLine("MEU PET",73,cyan);labelAt(91,73,persona.unread?"Carta*":"Carta",persona.unread?gold:cyan);
    snprintf(b,sizeof b,"Nivel %lu   %lu XP",1ul+pet.xp/100,(unsigned long)pet.xp);
    textLine(b,85,white);
    g.fillRoundRect(8,96,112,3,1,cardBlue);
    int progress=int(pet.xp%100)*112/100;
    if(progress)g.fillRect(8,96,progress,3,cyan);
    if(!note){
      if(rest.running){
        Tick limit=assist.restLimit();
        snprintf(b,sizeof b,"Descanso %lu s",(unsigned long)(rest.total>=limit?0:(limit-rest.total+999)/1000));
        textLine(b,105,gold);
      }else if(*song)scroll(song,105,n);
      else textLine("Toque para carinho",105,muted);
    }
  }else if(tab==STATUS_TAB){
    char b[32];
    textLine("META DIARIA",73,cyan);
    snprintf(b,sizeof b,"%u / %u min",unsigned(extra.history[0].focusMin),unsigned(extra.goal));
    textLine(b,86,white);
    if(!note)textLine("Ver status",105,muted);
  }else if(tab==MENU_TAB){
    textLine("MENU",73,cyan);
    textLine(items[selected],86,white);
    if(!note)textLine("Abrir menu",105,muted);
  }else{
    textLine(pause?"HORA DA PAUSA":focus.running?"EM FOCO":focus.total?"FOCO PAUSADO":"MODO FOCO",73,pause?gold:cyan);
    countdownBar(83);
    if(!note){
      char b[32];
      if(rest.running){
        Tick limit=assist.restLimit();
        snprintf(b,sizeof b,"Descanso %lu s",(unsigned long)(rest.total>=limit?0:(limit-rest.total+999)/1000));
        textLine(b,105,gold);
      }else if(*song)scroll(song,105,n);
      else if(pause)textLine("Beba agua e alongue",105,gold);
      else{
        snprintf(b,sizeof b,"Hoje %u/%u min",unsigned(extra.history[0].focusMin),unsigned(extra.goal));
        textLine(b,105,muted);
      }
    }
  }
  tabs();
}
void menuCards(){
  char b[16];labelAt(6,5,"MENU",cyan);
  snprintf(b,sizeof b,"%02d/%02d",selected-CLOCK+1,COUNT-CLOCK);labelAt(92,5,b,muted);
  for(int j=-2;j<=2;j++){
    int k=CLOCK+(selected-CLOCK+j+COUNT-CLOCK)%(COUNT-CLOCK);
    int y=18+(j+2)*18;
    g.fillRoundRect(4,y,120,16,4,j?cardBlue:activeBlue);
    textLine(items[k],y+4,j?muted:white);
    if(!j)g.fillTriangle(9,y+5,9,y+11,12,y+8,cyan);
  }
#if ARQ_TOUCH
  textLine("Deslize ou toque",114,cyan);
#else
  textLine("Escolha uma opcao",114,cyan);
#endif
}
void focusCard(Tick n){
  bool pause=pauseClock.running;
  textLine(pause?"HORA DA PAUSA":focus.running?"EM FOCO":focus.total?"FOCO PAUSADO":"MODO FOCO",4,pause?gold:cyan);
  eyes(pause?HAPPY:focus.running?FOCUSED:DRY,n);
  countdownBar(74);
  textLine(pause?"Pular 3s: encerrar":focus.running?"Em andamento":focus.total?"Retomar 3s: zerar":"Iniciar foco",99,white);
  g.fillRoundRect(3,111,122,15,4,pause?0x39c5:cardBlue);
  textLine(pause?"Beba agua e alongue":"Inicio: voltar",115,pause?gold:cyan);
}
void clockCard(Tick n){
  char b[8];clockString(b);
  const char *days[]={"Domingo","Segunda","Terca","Quarta","Quinta","Sexta","Sabado"};
  labelAt(4,4,weekdayIndex<0?"Sem data":days[weekdayIndex],muted);
  labelAt(80,4,wifi?" ONLINE":"OFFLINE",wifi?cyan:muted);
  eyes(life.sleeping(hour)?ASLEEP:DRY,n);
  textLine(b,75,white,2);
  const char *greeting=hour<6?"Boa noite":hour<12?"Bom dia":hour<18?"Boa tarde":"Boa noite";
  char welcome[22];
#ifdef ARQ_USER
  snprintf(welcome,sizeof welcome,"%s, %.8s!",greeting,ARQ_USER);
#else
  snprintf(welcome,sizeof welcome,"%s!",greeting);
#endif
  textLine(hour<0?"Sem hora NTP":welcome,94);
  g.fillRoundRect(3,107,122,17,5,cardBlue);textLine(dateText,112,cyan);
}
void productivity(){
  unsigned minutes=extra.history[0].focusMin;
  unsigned pct=extra.goal?minutes*100u/extra.goal:0;
  if(pct>100)pct=100;
  textLine("PRODUTIVIDADE",4,cyan);
  // Rotate one point by 1.8 degrees per step without per-frame trig calls.
  float x=0,y=-31;
  for(int i=0;i<200;i++){
    g.fillCircle(64+int(roundf(x)),50+int(roundf(y)),2,i<pct*2?cyan:cardBlue);
    float next=x*.99950656f-y*.03141076f;
    y=x*.03141076f+y*.99950656f;x=next;
  }
  char b[24];snprintf(b,sizeof b,"%u%%",pct);textLine(b,38,white,2);
  textLine("HOJE",57,muted);
  g.fillRoundRect(4,89,120,19,5,cardBlue);
  snprintf(b,sizeof b,"%u / %u min",minutes,unsigned(extra.goal));textLine(b,95,cyan);
  textLine("Ver dados do pet",115,muted);
}
void trophy(int id,bool popup){
  bool won=life.badges&(1<<id);
  uint16_t c=won?gold:muted;
  textLine(popup?"NOVA CONQUISTA":"CONQUISTAS",5,c);
  g.fillCircle(64,46,28,cardBlue);
  for(int k=0;k<3;k++){
    g.drawRoundRect(44+k,31+k,41-2*k,17-2*k,6-k,c);
    g.fillRoundRect(51,27,27,29,11,c);
    g.fillRect(51,27,27,13,c);
    g.fillRoundRect(54,30,21,23,9,cardBlue);
    g.fillRect(54,30,21,10,cardBlue);
  }
  g.fillRect(63,54,3,10,c);g.fillRect(54,63,21,3,c);
  textLine(badgeNames[id],78,c);
  g.fillRoundRect(5,91,118,18,4,cardBlue);
  textLine(popup?"+2 moedas":won?"Liberada!":"Bloqueada",96,white);
  if(!popup)textLine("Proxima conquista",115,muted);
}
#if ARQ_WEB
// Only the current weather card changes. Forecast pages keep their original controls.
void weatherCard(Tick n){
  const auto &slot=online::cache[feeds::WEATHER];
  int t;
  if(cursor || !outsideTemp(t,n)){online::drawFeed(n);return;}
  const auto &item=slot.data.list[0];
  const char *sky=strstr(item.title," C  ");
  if(!sky){online::drawFeed(n);return;}
  sky+=4;
  char b[36];snprintf(b,sizeof b,"%s 1/%d",online::city,slot.data.count);
  scroll(b,23,n-lastInput);
  if(!strcmp(sky,"Ceu limpo") && (hour>=18 || (hour>=0 && hour<6))){
    g.fillCircle(21,48,12,gold);g.fillCircle(26,44,11,navy);
  }else{
    if(!strncmp(sky,"Sol",3) || !strcmp(sky,"Ceu limpo")){
      g.fillCircle(21,48,9,gold);
      for(int i=0;i<8;i++){
        float a=i*.78539816f;
        g.drawLine(21+int(12*cosf(a)),48+int(12*sinf(a)),21+int(15*cosf(a)),48+int(15*sinf(a)),gold);
      }
    }
    if(strcmp(sky,"Ceu limpo")){
      g.fillCircle(13,53,6,muted);g.fillCircle(22,49,10,muted);
      g.fillCircle(31,53,6,muted);g.fillRect(13,52,18,8,muted);
      if(slot.data.rain)for(int i=0;i<3;i++)g.drawLine(14+8*i,61,12+8*i,64,cyan);
    }
  }
  snprintf(b,sizeof b,"%.*s C",int(sky-item.title)-4,item.title);
  g.setTextSize(2);g.setTextColor(white);g.setCursor(42,41);g.print(b);
  textLine(sky,66,cyan);
  g.fillRoundRect(2,77,124,15,4,cardBlue);
  scroll(item.detail,81,n-lastInput);
  snprintf(b,sizeof b,"Ha %lu min",(unsigned long)((n-slot.at)/60000));
  textLine(online::current==feeds::WEATHER?"Atualizando...":online::manual==feeds::WEATHER?"Na fila":
           slot.failed?"Falha ao atualizar":!wifi?"Sem WiFi":slot.data.rain && n-slot.at<900000?"Risco de chuva":b,97,slot.failed?gold:muted);
  textLine("Toque em Atualizar",113,cyan);
}
#endif
