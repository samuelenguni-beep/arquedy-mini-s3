#pragma once
// Included inside ui after the screen and application state declarations.
#include "Dimmer.h"
int sceneId(){
  return phone::pin>=0?1000+int(phone::pin):clearing?200:assist.pending?300+assist.first():taskDue?400+int(agenda.revision%500):int(page);
}
// Labels follow the same priority as action(). Only immutable strings are cached.
struct TouchActions {
  const char *first,*second;
  const char *hold="";
};
#if ARQ_WEB
TouchActions fitActions(); // App.h, depois de Fit.h
bool fitLinked();
#endif
const char *timerAction(const Watch &w){
  return w.running?"Pausar":w.total?"Retomar":"Iniciar";
}
TouchActions touchActions(){
  if(phone::pin>=0)return phone::compare()?TouchActions{"Recusar","Aceitar"}:TouchActions{"",""};
  if(clearing)return {"Cancelar","Apagar"};
  if(assist.pending)return {"Adiar","Fechar"};
  if(taskDue)return {"Adiar","Feito"};
  switch(page){
    case FACE:return {"Abas",tab==PET_TAB?"Afeto":tab==FOCUS_TAB?"Foco":tab==STATUS_TAB?"Status":"Menu"};
    case MENU:return {"Proximo","Abrir"};
    case CHRONO:return {watch.running?"Volta":"Menu",timerAction(watch),watch.running?"":"3s Zerar"};
    case POMODORO:
      if(pauseClock.running)return {"Menu","Pular","3s Encerrar"};
      return {"Menu",timerAction(focus),focus.running?"":"3s Zerar"};
    case COUNTDOWN:{
      auto &w=assist.timer;
      bool setup=!w.running && !w.total;
      return {setup?"+1 min":"",timerAction(w),setup?"1s +10 min":w.running?"":"3s Zerar"};
    }
    case GYM:return {"+Serie",rest.running?"Pausar":rest.total?"Retomar":"Descanso",training.running?"1s Salvar":""};
    case WATER:
#if ARQ_WEB
      if(fitLinked())return {"Menu","+250ml","1s Desfazer"};
#endif
      return {"Menu","+250ml",cfg.cups?"1s Desfazer":""};
    case RITMO:case RITMO_TREINO:
#if ARQ_WEB
      return fitActions();
#else
      return {"",""};
#endif
    case ALARM:
      if(assist.edit==1)return {"+1 h","Minutos"};
      if(assist.edit==2)return {"+1 min","Salvar","1s +10 min"};
      return {"Proximo","Editar",cfg.active&(1<<assist.alarmSlot)?"1s Desligar":"1s Ligar"};
    case LAPS:return {assist.lapCount>1?"Proxima":"","Menu"};
    case OPTIONS:return {"Proximo","Mudar","1s Salvar"};
    case STATUS:return {cursor==0?"Pet":cursor==1?"Perfil":"Meta","Menu"};
    case JOURNAL:return {life.count>1?"Proximo":"","Menu"};
    case TROPHIES:case SHOW:return {"Proxima","Menu"};
    case STORE:return {"Proximo",life.owned&(1<<cursor)?"Equipar":"Comprar"};
    case STYLES:return {"Proximo",extra.unlocked&(1<<cursor)?"Equipar":"Comprar"};
    case COLORS:case SIZE_PICK:return {"Mudar","Salvar"};
    case TASK_LIST:return {agenda.count>1?"Proxima":"",agenda.count?"Som":""};
    case DISPLAY_PREFS:return {"Proximo","Mudar"};
    case ENERGY:return {"Hibernar",powerAuto?"Mesa":extra.portable?"Automatico":"Portatil","1s Auto"};
    case HIBERNATE:return {"Tempo","Desligar","3s Hibernar"};
    case POWER_OFF:return {"Cancelar","Segure","3s Desligar"};
    case VOL:return {"Menos","Mais"};
    case PLAYER:return {"Proxima",phone::hid?"Play/Pausa":phone::snapshot().playing?"Pausar":"Tocar","1s Anterior"};
    case PAIR:
#if ARQ_BLE
      if(!phone::enabled)return {"HID","iPhone","1s Avisos"};
      return {"Menu","Musica",phone::linked()?"3s Apagar":"1s Perfis"};
#else
      return {"Menu","Menu"};
#endif
    case PORTAL:
#if ARQ_WEB
      return {"Menu",fetchBusy?"Aguarde":!onlineMode?"Ligar WiFi":!wifi&&!ap?"Criar rede":"Parar WiFi"};
#else
      return {"",""};
#endif
    case LOCAL_WEATHER:case HEADLINES:return {"Proxima","Atualizar"};
    case FOOTBALL:return {"Proximo","Atualizar"};
    case GAMES:{
      if(game.phase==Arcade::PICK)return {"Proximo","Jogar"};
      if(game.phase==Arcade::RESULT)return {"Jogos","Repetir"};
      switch(game.id){
        case 0:return {"","Tocar"};
        case 3:return {"Mudar","Jogar"};
        case 4:return {"","Pescar"};
        case 7:return {"Certo","Errado"};
        case 8:return {"Par","Impar"};
        default:return {"Esquerda","Direita"};
      }
    }
    case CLOCK:case QUESTS:case DAILY:case DIAG:return {"Menu",""};
    default:return {"",""};
  }
}
void controls(bool invalidate=false){
  auto actions=touchActions();
  bool modal=phone::pin>=0 || clearing || assist.pending || taskDue;
  const char *labels[]={actions.first,actions.second,modal?"":"Inicio",modal?"":"Cores"};
  int active=finger.down && !finger.ignore && finger.x>=240?finger.y/60:-1;
  static const char *previousLabels[4]={},*lastHint="";
  static int oldActive=-1;
  lcd.setTextWrap(false);
  for(int i=0;i<4;i++){
    const char *label=labels[i],*hint=i==1?actions.hold:"";
    if(!invalidate && previousLabels[i]==label && (i!=1 || lastHint==hint) &&
       (i==active)==(i==oldActive))continue;
    previousLabels[i]=label;
    int y=60*i;
    if(!*label){lcd.fillRect(242,y+2,76,56,0);continue;}
    bool pressed=i==active;
    uint16_t bg=pressed?0x07ff:i<2?0x1149:0x10c4;
    lcd.fillRoundRect(242,y+2,76,56,9,bg);
    int len=strlen(label),size=len<=6?2:1;
    // Keep the action 16 px tall even when a long word needs narrow glyphs.
    lcd.setTextSize(size,2);
    lcd.setTextColor(pressed?0:0xffff);
    lcd.setCursor(280-3*len*size,y+22-(*hint?7:0));
    lcd.print(label);
    if(*hint)nativeText(280-3*int(strlen(hint)),y+39,hint,pressed?0:cyan);
  }
  lastHint=actions.hold;oldActive=active;
}
Event readFinger(Tick n){
  static Tick poll=0;
  if(n-poll<10)return NONE;
  poll=n;
  int x=0,y=0;
  auto result=point(x,y);
  if(result==ft6336::ERROR || result==ft6336::CANCEL){
    // A failed transaction or second finger must never confirm a long press.
    stroke.active=portrait.tracking=false;
    finger.ignore=true;finger.down=false;keys.b.down=false;
    if(!touchOK)finger.wake(millis());
    return NONE;
  }
  bool pressed=result==ft6336::DOWN;
  int scene=sceneId();
  bool started=!finger.down;
  auto cmd=finger.sample(pressed,x,y,n,scene,scene==MENU,scene==FACE);
  // Brilho gradual (Dimmer.h): 8 s antes do prazo desce em 5 s até ~25% e apaga em 3 s;
  // ao acordar sobe do brilho atual ao escolhido no ritmo de 0 a 100% em 10 s.
  int top=finger.light?finger.pwm():0;
  if(life.sleeping(hour) && top>50 && scene!=DISPLAY_PREFS)top=50;
  int target=top;
  if(finger.automatic && !pressed && !finger.down)target=dimmer::idle(top,n-finger.last,Tick(finger.timeout)*1000);
  static bool waking=false;
  static int from=0;
  static Tick rampAt=0;
  if(scene==DISPLAY_PREFS)waking=false; // prévia do ajuste de brilho: aplica na hora
  else{
    if(!waking && target>applied){waking=true;from=applied<0?0:applied;rampAt=n;}
    if(waking){
      const int up=dimmer::rise(from,top,n-rampAt);
      if(up>=top)waking=false;
      if(up<target)target=up;
    }
  }
  light(target);
  if(!finger.light)rgb(0);
  if(pressed){
    if(n-lastInput>=3600000 && scene==FACE){
      missed=true;awayHours=(n-lastInput)/3600000;returnedAt=n;
    }
    static Tick observedAt=0;
    if(hour>=0 && (!observedAt || n-observedAt>=900000)){
      extra.observe(hour);moreDirty=true;observedAt=n;
    }
    lastInput=n;
  }
  keys.b.down=finger.down && !finger.ignore &&
    (finger.x>=240?(finger.y>=60 && finger.y<120):(scene==FACE || (scene!=MENU && finger.x>=120)));
  keys.b.since=finger.start;
  if(surfaceInput(scene,cmd,pressed,x,n)){
    stroke.active=portrait.tracking=false;return NONE;
  }
  bool petView=scene==FACE && tab==PET_TAB && !finger.ignore;
  if(pressed && started && petView && x<240 && y>=30 && y<132 && visit==HOME_FACE)stroke.begin(x,y);
  if(!petView || (pressed && (x>=240 || y>=210)))stroke.active=false;
  portrait.tracking=stroke.active && pressed;
  if(portrait.tracking){
    stroke.move(x,y);portrait.gazeX=(x-120)/16;portrait.gazeY=(y-80)/19;
  }
  if(petView && !pressed && !finger.down){
    if(stroke.active){
      Mood motion=stroke.finish(finger.last-finger.start);
      stroke.active=false;
      if(motion!=DRY){gestureMood=motion;return B;}
    }
    if(cmd==Finger::RIGHT && finger.x<240 && !life.sleeping(hour)){
      if(visit!=HOME_FACE){
        if(visit==HOUSE && finger.y<173){
          persona.room=(persona.room+1)%4;persona.change(CURIOSITY,1);personaDirty=true;
        }else visit=HOME_FACE;
        return NONE;
      }
      if(finger.y>=133 && finger.y<158){
        visit=finger.x<80?HOUSE:finger.x<160?PROFILE:MAIL;
        if(visit==MAIL && persona.unread){persona.unread=0;personaDirty=true;}
        duration=0;return NONE;
      }
    }
    if(cmd!=Finger::IDLE)visit=HOME_FACE;
  }
  using F=Finger;
  switch(cmd){
    case F::LEFT:case F::NEXT:return A;
    case F::RIGHT:return B;
    case F::LONG_B:return HOLD;
    case F::LONGER_B:return RESET;
    case F::HOME:return BACK;
    case F::PALETTE:return BOTH;
    case F::PREV:
      selected=selected==CLOCK?COUNT-1:selected-1;
      return NONE;
    case F::ROW:
      selected=CLOCK+(selected-CLOCK+finger.rowOffset()+COUNT-CLOCK)%(COUNT-CLOCK);
      return B;
    case F::TAB:
      tab=finger.tabIndex();duration=0;
      return tab==MENU_TAB?B:NONE;
    case F::SWIPE_LEFT:return A;
    case F::SWIPE_RIGHT:tab=(tab+3)%4;duration=0;return NONE;
    default:return NONE;
  }
}
