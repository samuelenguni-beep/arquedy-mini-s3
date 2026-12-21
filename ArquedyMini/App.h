#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include "Config.h"
#if ARQ_TOUCH
#include "BoardS3.h"
#else
#include <Adafruit_ST7735.h>
#endif
#include <SPI.h>
#include <time.h>
#include "Phone.h"
#ifdef ARDUINO_ARCH_ESP32
#include <atomic>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <sys/time.h>
#if ARQ_TOUCH
#include <driver/rtc_io.h>
#endif
#include <esp_sntp.h>
#include <nvs.h>
#endif
#include "Persona.h"
#include "Face.h"
#include "Arcade.h"
#if ARQ_WEB
#include <WebServer.h>
#include <esp_http_client.h>
#include <esp_tls.h>
#include <esp_idf_version.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509.h>
#include <errno.h>
#include <esp_crt_bundle.h>
#include "Bulletin.h"
#ifdef ARQ_API_URL
#include "Summary.h"
#endif
#include <Update.h>
#include <esp_ota_ops.h>
#include "Panel.h"
#endif
#include "Assistant.h"
namespace ui {
using namespace arq;
#if !ARQ_TOUCH
Adafruit_ST7735 lcd(CS_PIN,DC_PIN,RST_PIN);
#endif
#include "IndexedCanvas.h"
IndexedCanvas g;
Preferences memory;
Save state;
Plus extra;
Arcade game;
Watch pauseClock,training;
int sessionSets=0,cycle=0;
bool closeBy=false;
unsigned lastCelebrate=0;
bool radioOnly=false;
#if ARQ_BLE
bool wifiPending=false,prepared=false;
Tick radioBoot=0;
int remembered=0;
radio::Profile queued=radio::OFF;
#endif
bool moreDirty=false,moreError=false;
Tick gameTick=0,breakLimit=300000;
bool gotPrize=false;
const char *styles[]={"Original","Bigode","Tiara","Diamante"};
const int costs[]={0,8,15,24};
Life &life=state.life;
Acting acting;
Portrait portrait;
int cursor=0;
bool wasConnected=false, synced=false, clearing=false;
Tick lastPet=0, speechAt=0;
uint32_t seed=0x4201783;
uint32_t dice(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
Pet &pet=state.pet;
Keys keys;
Watch watch,focus,rest;
Assistant assist;
Settings &cfg=assist.cfg;
char dateText[20]="Sem data";
bool nv=false,configError=false;
#include "PersonaStore.h"
#include "Agenda.h"
void readSettings(){
  Settings x,y;
  if(memory.getBytesLength("auxA")==sizeof x)memory.getBytes("auxA",&x,sizeof x);
  if(memory.getBytesLength("auxB")==sizeof y)memory.getBytes("auxB",&y,sizeof y);
  if(x.valid() && (!y.valid() || int32_t(x.seq-y.seq)>0))cfg=x;
  else if(y.valid())cfg=y;
}
void writeSettings(){
  if(!nv || !assist.changed)return;
  Settings next=cfg,check;
  next.seq++;next.checksum=next.sum();
  const char *key=next.seq%2?"auxA":"auxB";
  configError=memory.putBytes(key,&next,sizeof next)!=sizeof next ||
    memory.getBytes(key,&check,sizeof check)!=sizeof check || !check.valid() || check.seq!=next.seq;
  if(!configError){cfg=next;assist.changed=false;}
}
Touch touch;
enum Screen { FACE, MENU, CLOCK, CHRONO, PORTAL, GAMES, POMODORO, GYM, PAIR, PLAYER, COUNTDOWN, WATER, ALARM, LAPS, OPTIONS, STATUS, COLORS, SIZE_PICK, QUESTS, TROPHIES, STORE, JOURNAL, SHOW, STYLES, DAILY, DIAG, VOL, ENERGY, HIBERNATE, POWER_OFF, LOCAL_WEATHER, FOOTBALL, HEADLINES, DISPLAY_PREFS, TASK_LIST, RITMO, RITMO_TREINO, COUNT };
Screen page=FACE;
enum Shortcut { PET_TAB, FOCUS_TAB, STATUS_TAB, MENU_TAB };
int tab=PET_TAB;
int weekdayIndex=-1;
Tick awardAt=0;
int awardId=-1;
const char *items[]={"Pet","Menu","Relogio","Cronometro","Painel WiFi","Jogos","Foco","Treino","Bluetooth","Musica do iPhone","Temporizador","Hidratacao","Alarmes","Voltas","Ajustes","Status do pet","Cor dos olhos","Tamanho dos olhos","Missoes","Conquistas","Acessorios","Diario","Expressoes","Colecao","Semana","Sistema","Volume do iPhone","Energia","Hibernar","Desligar","Clima","Sao Paulo FC","Noticias","Tela e som","Tarefas","Ritmo","Treino Ritmo"};
static_assert(sizeof items/sizeof *items==COUNT,"menu");
int selected=CLOCK, hour=-1, minuteOfHour=0;
bool dirty=false, wifi=false, saveFailed=false;
Tick saveAt=0,lastMinute=0,lastInput=0,lastFrame=0,noticed=0,duration=0,clockAt=0,ledAt=0;
Mood reaction=DRY;
const char *message="";
constexpr uint16_t white=0xffff, muted=0x9d37, cyan=0x76fb, pink=0xfab6, gold=0xfe29;
#include "Battery.h"
Battery battery;
// Energia automatica: Mesa na tomada, Portatil so na bateria (chave powerAuto na NVS).
bool powerAuto=false;
Tick batteryWarnAt=0,batteryTryAt=0;
#ifndef RTC_DATA_ATTR
#define RTC_DATA_ATTR
#endif
// Sobrevive a hibernacao: ao acordar de uma hibernacao por bateria nao ha carencia de 2 min.
RTC_DATA_ATTR bool batterySleep=false;
#if ARQ_TOUCH
#include "Surface.h"
#endif
void notice(const char *s,Mood mood,Tick n,Tick length=2600){
  noticed=n;duration=length;message=s;reaction=mood;
}
void load(){
  nv=memory.begin("arquedy",false);
  if(!nv){saveFailed=true;return;}
  loadPersona();
  loadAgenda();
  readSettings();
  Plus x1,x2;
  if(memory.getBytesLength("plus1")==sizeof x1)memory.getBytes("plus1",&x1,sizeof x1);
  if(memory.getBytesLength("plus2")==sizeof x2)memory.getBytes("plus2",&x2,sizeof x2);
  if(x1.valid() && (!x2.valid() || int32_t(x1.seq-x2.seq)>0))extra=x1;
  else if(x2.valid())extra=x2;
  Save x,y;
  if(memory.getBytesLength("v4a")==sizeof x)memory.getBytes("v4a",&x,sizeof x);
  if(memory.getBytesLength("v4b")==sizeof y)memory.getBytes("v4b",&y,sizeof y);
  if(auto current=latest(x,y)){
    state=*current;
    // Registro anterior ao v4: já migrado, só ocupava espaço na NVS.
    for(const char *k:{"a","b"})if(memory.getBytesLength(k))memory.remove(k);
    return;
  }
  Record a,b;
  if(memory.getBytesLength("a")==sizeof a)memory.getBytes("a",&a,sizeof a);
  if(memory.getBytesLength("b")==sizeof b)memory.getBytes("b",&b,sizeof b);
  dirty=migrate(state,a,b);
}
void commit(Tick n){
  saveAt=n;writeSettings();savePersona();
  if(nv && moreDirty){
    Plus next=extra,check;next.seq++;next.crc=next.sum();const char *k=next.seq%2?"plus1":"plus2";
    moreError=memory.putBytes(k,&next,sizeof next)!=sizeof next ||
      memory.getBytes(k,&check,sizeof check)!=sizeof check || !check.valid() || check.seq!=next.seq;
    if(!moreError){extra=next;moreDirty=false;}
  }
  if(!dirty || !nv)return;
  Save r=state; r.seq++;r.crc=r.checksum();
  const char *key=r.seq%2?"v4a":"v4b";
  Save check;
  saveFailed=memory.putBytes(key,&r,sizeof r)!=sizeof r ||
    memory.getBytes(key,&check,sizeof check)!=sizeof check || !check.valid() || check.seq!=r.seq;
  if(!saveFailed){state=r;dirty=false;}
}
void bell(const char *s,Tick n){
  notice(s,HAPPY,n,5500);
#if ARQ_TOUCH
  sound::play(sound::RING);
#elif ARQ_LED
  digitalWrite(11,HIGH);ledAt=n;
#endif
}
void textLine(const char*,int,uint16_t=white,int=1);
#include "Portal.h"
#if ARQ_TOUCH
#include "ControlsS3.h"
#endif
#include "Power.h"
void scroll(const char*,int,Tick);
#if ARQ_WEB
#include "Fit.h"
#if ARQ_TOUCH
bool fitLinked(){return fit::box.linked;}
// Barra lateral das telas do Ritmo. Mesma prioridade de fit::action().
TouchActions fitActions(){
  if(fit::blocked)return {"","Tentar",fit::box.count?"3s Descartar":""};
  if(!fit::box.linked)return {"",fit::pin[0]?"Novo codigo":"Gerar codigo"};
  if(page==RITMO)return {"Proximo","Atualizar"};
  if(!fit::plan.count)return {"","Sincronizar"};
  if(fit::edit)return {"Menos","Mais","1s Avancar"};
  if(fit::remaining)return {"",fit::paused?"Retomar":"Pausar"};
  return {"Confirmar","Atualizar","1s Ajustar"};
}
#endif
#endif
#include "Online.h"
// Le a bateria a cada 2 s (8 amostras), troca Mesa/Portatil no modo automatico, avisa com
// a bateria fraca e, no nivel critico, grava tudo e hiberna 30 min antes de a tensao cair
// ao ponto de reiniciar no meio de uma gravacao.
void batterySample(Tick n){
#if ARQ_BATTERY
  long sum=0;
  for(int i=0;i<8;i++)sum+=analogReadMilliVolts(ARQ_BATTERY_PIN);
  battery.add(int(sum/8),n);
#else
  (void)n;
#endif
}
void batteryTick(Tick n){
#if ARQ_BATTERY
  if(battery.valid&&n-battery.sampledAt<Battery::SAMPLE_MS)return;
  batterySample(n);
  if(powerAuto&&battery.source!=Battery::SRC_UNKNOWN&&battery.onBattery()!=bool(extra.portable)){
    extra.portable=battery.onBattery();
#if ARQ_WEB
    if(onlineMode)WiFi.setSleep(extra.portable);
#endif
    notice(extra.portable?"Bateria: Portatil":"Tomada: Mesa",CURIOUS,n);
  }
#if ARQ_BATTERY_GUARD
  if(!battery.low())batteryWarnAt=0;
  else if(!batteryWarnAt||n-batteryWarnAt>=1800000){batteryWarnAt=n;notice("Bateria fraca",SAD,n);}
  if(battery.critical(n)&&(!batteryTryAt||n-batteryTryAt>=60000)){
    batteryTryAt=n;batterySleep=true;
    notice("Bateria acabando",SAD,n);
    finishPower(n,time(nullptr)+1800);
    batterySleep=false; // so chega aqui se nao conseguiu hibernar; tenta de novo em 1 min
  }
#endif
#else
  (void)n;
#endif
}
void gameAction(Tick n,Event e){
  if(game.phase==Arcade::PICK){
    if(e==A)game.id=(game.id+1)%10;
    if(e==B)game.begin(n,dice());
  }else if(game.phase==Arcade::RESULT){
    if(e==A)game.phase=Arcade::PICK;
    if(e==B)game.begin(n,dice());
  }else{
    game.tick(n,dice(),e);
    if(game.phase==Arcade::RESULT){
      if(game.won){
        Persona::advance(persona.days[0].wins);
        persona.change(PLAYFUL,1);persona.score(1);personaDirty=true;
      }
      gotPrize=extra.pay(game,pet,life.coins);moreDirty=dirty=true;
      if(game.record || gotPrize)commit(n);
    }
  }
}
void action(Event e,Tick n){
  if(page==GAMES && !clearing && phone::pin<0 && !assist.pending && !taskDue && (e==A||e==B||e==NONE)){
    gameAction(n,e);return;
  }
  if(e==NONE)return;
  lastInput=n;
  awardId=-1;
  if(phone::pin>=0){
    if(phone::compare() && (e==A || e==B))phone::answer(e==B);
    return;
  }
  if(clearing){
    clearing=false;
    if(e==B){phone::forget();notice("Pedido enviado",DRY,n);}
    return;
  }
  if(assist.pending){
    if(e==A || e==B)assist.ack(e==A,n);
    return;
  }
  if(taskDue){
    if(e==A || e==B){
      Agenda &next=editAgenda();
      if(!next.resolve(0,e==A,time(nullptr)) || !saveAgenda(next))
        notice("Erro ao salvar",SAD,n);
      else {
        if(e==B){Persona::advance(persona.days[0].tasks);persona.score(2);personaDirty=true;}
        duration=0;
      }
    }
    return;
  }
#if ARQ_WEB
  // Cores (BOTH) continua abrindo a paleta também nas telas do Ritmo.
  if((page==RITMO||page==RITMO_TREINO)&&e!=BACK&&e!=BOTH){fit::action(e,n);return;}
#endif
  if(e==BACK){
#if ARQ_WEB
    fit::edit=0;
#endif
    duration=0;
    if(page==GAMES){
      if(game.phase==Arcade::RESULT)notice(game.won?"Mandou bem!":"Foi por pouco!",game.won?PROUD:SAD,n);
      game.phase=Arcade::PICK;
    }
    if(page==OPTIONS)writeSettings();
    assist.edit=0;page=FACE;return;
  }
  if(e==BOTH){if(page==GAMES)game.phase=Arcade::PICK;if(page==OPTIONS)writeSettings();assist.edit=0;page=COLORS;duration=0;return;}
  if(page==FACE){
    if(e==A){tab=(tab+1)%4;duration=0;}
    else if(e==B && tab!=PET_TAB){
      page=tab==FOCUS_TAB?POMODORO:tab==STATUS_TAB?STATUS:MENU;
      cursor=0;duration=0;assist.edit=0;assist.index=0;
      if(page!=MENU)selected=page;
    }else if(e==B){
#if !ARQ_TOUCH
      extra.observe(hour);moreDirty=true;
#endif
      auto phase=life.mood(pet,hour,focus.running,false);
      bool eligible=!touch.rewarded || n-touch.rewardAt>=60000;
      Mood m=touch.pet(pet,n,life.dailyXP<10);
      bool earned=eligible && m!=ANNOYED;
      if(life.patience<15)m=ANNOYED;
      bool gentle=gestureMood==SWEET || gestureMood==LOVE_EYES;
      if(gestureMood!=DRY && (gentle || m!=ANNOYED))m=gestureMood;
      gestureMood=DRY;
      persona.pat(m==ANNOYED,gentle,earned);personaDirty=true;
#if ARQ_TOUCH
      if(!life.sleeping(hour))sound::play(m==ANNOYED?sound::GRUMBLE:gentle?sound::PURR:
          m==LAUGH || m==FUN?sound::GIGGLE:m==CONFUSED?sound::WHIRL:sound::PAT);
#endif
      life.pat(pet,earned,m==ANNOYED);dirty=true;
      if(n-lastPet>3600000 && m!=ANNOYED){life.entry(RETURNED);notice("Lembrou de mim?",SWEET,n);}
      else if(phase==ASLEEP)notice("Serio? A essa hora?",ANNOYED,n);
      else notice(life.say(m==HAPPY?phase:m,dice()),m,n);
      lastPet=n;speechAt=n;
    }else if(e==HOLD)page=CLOCK;
    else if(e==RESET){page=ENERGY;cursor=0;duration=0;}
  }else if(page==MENU){
    if(e==A)selected=selected+1==COUNT?CLOCK:selected+1;
    if(e==B){
      page=Screen(selected);cursor=0;duration=0;
      if(page==PLAYER && !phone::enabled)page=PAIR;
#if ARQ_WEB
      if(page==RITMO_TREINO && !fit::box.linked)page=RITMO;
      if(page==RITMO||page==RITMO_TREINO){fit::changedSlide=n;fit::edit=fit::slide=0;if(fit::box.linked)fit::wake();}
#else
      if(page==RITMO||page==RITMO_TREINO)page=PORTAL;
#endif
      assist.edit=0;assist.index=0;
      if(page==STORE)cursor=life.gear;
      if(page==STYLES)cursor=extra.style;
      if(page==GAMES)game.phase=Arcade::PICK;
    }
#if ARQ_WEB
  }else if(page>=LOCAL_WEATHER && page<=HEADLINES){online::actionFeed(e,n);
#endif
  }else if(page==PORTAL){panelAction(e,n);
  }else if(page==TASK_LIST){
    if(e==A && agenda.count)cursor=(cursor+1)%agenda.count;
#if ARQ_TOUCH
    if(e==B && cursor<agenda.count){
      auto tune=agenda.items[cursor].tune;
      if(tune<2)sound::play(tune?sound::DROPS:sound::BLOOM);
      else notice("Silencioso",DRY,n);
    }
  }else if(page==DISPLAY_PREFS){
    if(e==A)cursor=1-cursor;
    if(e==B){
      if(!cursor)finger.brightness=finger.brightness%100+10;
      else finger.timeout=finger.timeout==30?60:finger.timeout==60?120:finger.timeout==120?300:30;
      finger.wake(n);light(finger.light);
      if(!nv || !memory.putUInt("screen1",finger.timeout*1000+finger.brightness))
        notice("Erro ao salvar",SAD,n);
    }
#endif
  }else if(page==ENERGY){
#if ARQ_TOUCH
    if(e==HOLD){
      finger.automatic=!finger.automatic;
      if(!nv || !memory.putBool("autoDim",finger.automatic))notice("Erro ao salvar",SAD,n);
    }
#endif
    if(e==A){page=HIBERNATE;cursor=0;}
    // B: Mesa -> Portatil -> Automatico (pela bateria) -> Mesa.
    if(e==B){
      if(powerAuto){powerAuto=false;extra.portable=false;}
      else if(extra.portable)powerAuto=true;
      else extra.portable=true;
      if(powerAuto&&battery.source!=Battery::SRC_UNKNOWN)extra.portable=battery.onBattery();
      if(nv&&memory.putUChar("powerAuto",powerAuto)!=1)notice("Erro ao salvar",SAD,n);
      moreDirty=true;commit(n);
#if ARQ_WEB
      if(onlineMode)WiFi.setSleep(extra.portable);
#endif
      if(!nv || moreError)notice("Erro ao salvar",SAD,n);
    }
  }else if(page==HIBERNATE || page==POWER_OFF){
    if(e==A && page==HIBERNATE)cursor=(cursor+1)%5;
    else if(e==A)page=FACE;
    if(e==B && page==HIBERNATE)page=POWER_OFF;
    else if(e==RESET)ending=true;
  }else if(page==VOL){
    if((e==A || e==B) && !phone::send(e==B?5:6))notice("Conecte o iPhone",DRY,n);
  }else if(page==STYLES){
    if(e==A)cursor=(cursor+1)%4;
    if(e==B){
      if(!(extra.unlocked&(1<<cursor))){
        if(life.coins<uint32_t(costs[cursor])){notice("Faltam moedas",DRY,n);return;}
        life.coins-=costs[cursor];extra.unlocked|=1<<cursor;
      }
      extra.style=cursor;moreDirty=dirty=true;commit(n);page=FACE;
    }
  }else if(page==PAIR){
#if ARQ_BLE
    if(!phone::enabled){
      if(e==A || e==B || e==HOLD){
        queued=e==A?radio::KEYS:e==HOLD?radio::ALERTS:radio::MEDIA;
      }
      return;
    }
    if(e==RESET)clearing=true;
    else if(e==HOLD && !phone::linked()){
      phone::reselect=true;
    }else if(e==A)page=MENU;
    else if(e==B)page=PLAYER;
#else
    page=MENU;
#endif
  }else if(page==COUNTDOWN){
    auto &w=assist.timer;
    if(e==A && !w.running && !w.total){
      cfg.minutes=cfg.minutes==120?1:cfg.minutes+1;assist.changed=true;
    }
    if(e==HOLD && !w.running && !w.total){
      cfg.minutes=(cfg.minutes+9)%120+1;assist.changed=true;
    }
    if(e==B){writeSettings();w.toggle(n);}
    if(e==RESET)notice(w.clear()?"Zerado":"Pause primeiro",DRY,n);
  }else if(page==WATER){
    if(e==A)page=MENU;
#if ARQ_WEB
    if(fit::box.linked&&(e==B||e==HOLD)){fit::drink(e==HOLD,n);return;}
#endif
    if(e==B){assist.drink(n);notice(cfg.cups==cfg.waterGoal?"Meta atingida!":"+250 ml",HAPPY,n);}
    if(e==HOLD && cfg.cups){cfg.cups--;assist.changed=true;notice("-250 ml",DRY,n);}
  }else if(page==LAPS){
    if(e==A && assist.lapCount)assist.index=(assist.index+1)%assist.lapCount;
    if(e==B)page=MENU;
  }else if(page==ALARM){
    auto &slot=assist.alarmSlot;auto &step=assist.edit;auto &d=assist.draft;
    if(e==A){
      if(!step)slot=(slot+1)%3;
      else if(step==1)d=(d+60)%1440;
      else d=d/60*60+(d%60+1)%60;
    }
    if(e==HOLD){
      if(!step){cfg.active^=1<<slot;assist.changed=true;writeSettings();}
      else if(step==2)d=d/60*60+(d%60+10)%60;
    }
    if(e==B){
      if(!step){d=cfg.alarm[slot];step=1;}
      else if(step==1)step=2;
      else{
        cfg.alarm[slot]=d;cfg.active|=1<<slot;step=0;
        assist.changed=true;writeSettings();notice(configError?"Erro ao salvar":"Alarme salvo",HAPPY,n);
      }
    }
  }else if(page==OPTIONS){
    if(e==A)cursor=(cursor+1)%4;
    if(e==HOLD){writeSettings();page=MENU;if(configError || !nv)notice("Erro ao salvar",DRY,n);}
    if(e==B){
      if((cursor==0 && (focus.running || focus.total)) || (cursor==1 && (rest.running || rest.total))){
        notice("Zere o tempo antes",DRY,n);return;
      }
      switch(cursor){
        case 0:cfg.work=(cfg.work+1)%4;break;
        case 1:cfg.rest=(cfg.rest+1)%6;break;
        case 2:cfg.waterGoal=cfg.waterGoal%20+1;break;
        case 3:cfg.reminder=(cfg.reminder+1)%5;assist.waterAt=n;assist.delayed&=~8;break;
      }
      assist.changed=true;
    }
  }else if(page==SIZE_PICK){
    if(e==A){life.size=(life.size+1)%3;dirty=true;}
    if(e==B){commit(n);page=FACE;}
  }else if(page==STORE){
    if(e==A)cursor=(cursor+1)%5;
    if(e==B){
      if(life.equip(cursor)){dirty=true;commit(n);notice("Equipado!",PROUD,n);}
      else notice("Faltam moedas",DRY,n);
    }
  }else if(page==JOURNAL || page==TROPHIES || page==SHOW || page==STATUS){
    int total=page==SHOW?int(MOOD_COUNT):page==TROPHIES?8:page==STATUS?3:life.count?life.count:1;
    if(e==A)cursor=(cursor+1)%total;
    if(e==B)page=MENU;
  }else if(page==CHRONO || page==POMODORO){
    Watch &w=page==CHRONO?watch:focus;
    if(e==A && page==CHRONO && w.running){
      assist.mark(w.total);notice("Volta registrada",HAPPY,n,1000);
    }else if(e==A)page=MENU;
    if(page==POMODORO && pauseClock.running){
      if(e==B){pauseClock=Watch{};focus.toggle(n);}
      if(e==RESET){pauseClock=Watch{};cycle=0;}
      return;
    }
    if(e==B)w.toggle(n);
    if(e==RESET){
      if(w.clear()){if(page==CHRONO)assist.lapCount=0;notice("Zerado",DRY,n);}
      else notice("Pause primeiro",DRY,n);
    }
  }else if(page==GYM){
    if(e==A){
      if(!training.running)training.toggle(n);
      sessionSets++;extra.history[0].sets++;moreDirty=true;
      life.gym(pet);dirty=true;rest.running=false;rest.clear();rest.toggle(n);
      notice("Serie +1",HAPPY,n,1000);
    }
    if(e==HOLD && training.running){
      extra.finishWorkout(training.total/1000,sessionSets);training=Watch{};sessionSets=0;rest=Watch{};
      moreDirty=true;commit(n);notice("Treino salvo!",PROUD,n);return;
    }
    if(e==B)rest.toggle(n);
    if(e==RESET)notice(rest.clear()?"Descanso zerado":"Pause primeiro",DRY,n);
  }else if(page==PLAYER){
    if(e==RESET)return;
    if(!phone::send(e==A?3:e==HOLD?4:2))notice("AMS indisponivel",DRY,n);
  }else if(page==COLORS){
    if(e==A){pet.palette=(pet.palette+1)%4;dirty=true;}
    if(e==B){commit(n);page=FACE;}
  }else if(e==A || e==B)page=MENU;
}
void textLine(const char *s,int y,uint16_t c,int size){
  g.setTextSize(size);g.setTextColor(c);
  int x=(128-int(strlen(s))*6*size)/2;
  g.setCursor(x<0?0:x,y);g.print(s);
}
void scroll(const char *s,int y,Tick n){
  int len=strlen(s);if(len<=20){textLine(s,y);return;}
  char buf[21]={};
  int pos=(n/300)%(len+4);
  for(int i=0;i<20;i++){int j=(pos+i)%(len+4);buf[i]=j<len?s[j]:' ';}
  textLine(buf,y);
}
void eyes(Mood m,Tick n){
#if ARQ_TOUCH
  faceColor=tint(m,pet.palette);
#endif
  portrait.paint(g,m,n,n-acting.began,life,pet.palette,seed,1+pet.xp/100);
}
const char* const expressions[]={"Ironico","Carinhoso","Brincalhao","Com sono","Feliz","Irritado","Focado","Musical","Curioso","Dormindo","Triste","Entediado","Rindo","Piscadinha","Espirro","Mosca","Borboleta","Confuso","Surpreso","Bocejo","Apaixonado","Orgulhoso","Timido","Suando","Bravo","Pensando","Sonhando","Estrelinhas"};
static_assert(sizeof expressions/sizeof *expressions==MOOD_COUNT,"expressoes");
void timerText(Tick t){
  char b[22];unsigned sec=t/1000;
  snprintf(b,sizeof b,"%02u:%02u:%02u",sec/3600,sec/60%60,sec%60);
  textLine(b,48,white,2);
}
void taskCard(int i){
  const auto &task=agenda.items[i];
  time_t stamp=task.due;
  struct tm local={};localtime_r(&stamp,&local);
  char line[24];
  strftime(line,sizeof line,"%d/%m/%Y  %H:%M",&local);
  textLine(line,36,cyan);
  snprintf(line,sizeof line,"%.20s",task.title);
  textLine(line,56);
  if(strlen(task.title)>20)textLine(task.title+20,70);
}
#include "Screens.h"
#include "Dashboard.h"
void draw(Tick n){
#if ARQ_TOUCH
  if(surfaceDraw(n))return;
#endif
  g.fillScreen(navy);char b[40];
  auto track=phone::snapshot();
  bool note=n-noticed<duration;
  int code=phone::pin;
  if(code>=0){
    clearing=false;
    note=false;
    textLine("Parear iPhone",25,cyan);
    snprintf(b,sizeof b,"%06d",code);textLine(b,54,white,3);
    if(phone::compare()){textLine("Mesmo codigo?",87);textLine("Recusar ou aceitar?",106,cyan);}
    else textLine("Digite no iPhone",94);
  }else if(clearing){
    note=false;textLine("Apagar vinculos",34);textLine("BLE do pet?",49);
    textLine("Cancelar ou apagar?",87,gold);
  }else if(assist.pending){
    note=false;
    int id=assist.first();
    if(id<3)snprintf(b,sizeof b,"%s",extra.notes[id]);
    else snprintf(b,sizeof b,"%s",id==3?"Hora da agua":"Tempo esgotado");
    textLine(b,4,gold);eyes(SURPRISE,n);
    textLine("Adiar por 5 min",97,cyan);textLine("Ou fechar aviso",112);
  }else if(taskDue){
    note=note && !strcmp(message,"Erro ao salvar");
    auto &first=agenda.items[0];
    textLine(time(nullptr)>=first.due+60?"ATRASADA":"TAREFA",5,gold,2);
    textLine(first.priority==2?"Prioridade alta":first.priority?"Prioridade normal":"Prioridade baixa",24,cyan);
    taskCard(0);
    textLine("Adiar por 5 min",91,cyan);textLine("Ou marcar como feito",108);
  }else if((page==FACE || page==POMODORO) && awardId>=0 && n-awardAt<2800 && !note){
    trophy(awardId,true);
  }else if(page==FACE){
    Mood base=life.mood(pet,hour,focus.running,track.playing);
    if(!focus.running && !track.playing && !life.sleeping(hour))base=persona.emotion(base);
    Mood current=acting.run(base,n,dice());
    if(!note && rest.running)current=SWEAT;
    if(!note && pauseClock.running)current=SLEEPY;
    if(ARQ_BATTERY_GUARD && !note && battery.low())current=SLEEPY;
    if(!note && assist.timer.running && !focus.running)current=THINK;
    if(n<1600 && !note)current=n<600?SLEEPY:SURPRISE;
#if ARQ_TOUCH
    if(finger.automatic && n-finger.last>=30000 && !focus.running && !note)
      current=n-finger.last>=180000?ASLEEP:SLEEPY;
#endif
    dashboard(n,note?reaction:current,note,track.playing?track.title:"");
  }else if(page==MENU){
    menuCards();
  }else{
    if(page!=STORE && page!=GAMES && page!=POMODORO && page!=CLOCK &&
       page!=TROPHIES && !(page==STATUS && cursor==0)){
      bool portraitPage=page==SHOW || page==STYLES || page==COLORS || page==SIZE_PICK;
      if(!portraitPage)g.fillRoundRect(3,3,122,17,5,cardBlue);
      const char *title=items[page];
#if ARQ_WEB
      if(page==LOCAL_WEATHER){
#ifdef ARQ_API_URL
        title="Clima / API";
#else
        title="Clima / direto";
#endif
      }
#endif
      textLine(title,portraitPage?4:8,cyan);
    }
    switch(page){
      case PORTAL:panelDraw(n);break;
#if ARQ_WEB
      case LOCAL_WEATHER:weatherCard(n);break;
      case FOOTBALL:case HEADLINES:online::drawFeed(n);break;
#endif
      case GAMES:gameDraw(n);break;
      case STYLES:
        textLine(styles[cursor],80);eyes(DRY,n);accent(cursor);
        snprintf(b,sizeof b,"Comprar: %d moedas",costs[cursor]);textLine(extra.unlocked&(1<<cursor)?"Equipar":b,102,gold);break;
      case TASK_LIST:
        if(!agenda.count){
          textLine(agendaError?"Erro de leitura":"Sem tarefas",45,gold);
          textLine("Painel > Rotina",78,cyan);
        }else{
          if(cursor>=agenda.count)cursor=0;
          taskCard(cursor);
          snprintf(b,sizeof b,"Tarefa %d de %d",cursor+1,agenda.count);
          textLine(b,89,gold);
          textLine(hour<0?"Ajuste o relogio":"Som: ouvir alerta",108,cyan);
        }
        break;
#if ARQ_TOUCH
      case DISPLAY_PREFS:
        snprintf(b,sizeof b,"Brilho %d%%",finger.brightness);
        textLine(b,30,cursor?white:cyan);
        g.fillRoundRect(14,45,100,6,3,cardBlue);
        g.fillRoundRect(14,45,finger.brightness,6,3,gold);
        snprintf(b,sizeof b,"Apagar em %d s",finger.timeout);
        textLine(b,62,cursor?cyan:white);
        textLine(finger.automatic?"Reduz na metade":"Auto OFF em Energia",79,muted);
        textLine("Escolha e ajuste",101);
        break;
#endif
      case ENERGY:
        textLine(powerAuto?"Automatico":extra.portable?"Portatil":"Mesa",30,white,2);
        textLine(powerAuto?(extra.portable?"agora Portatil":"agora Mesa"):"Modo de energia",61,cyan);
        textLine("1s no modo: auto",78);
#if ARQ_TOUCH
        textLine(finger.automatic?"Auto ligado (1s)":"Auto desligado (1s)",94,muted);
#else
        textLine("Voltar ao inicio",94,muted);
#endif
        break;
      case HIBERNATE:
        snprintf(b,sizeof b,"%u min",naps[cursor]);textLine(b,28,white,2);
        textLine("Tempo: mudar duracao",51);textLine("Desligar: confirmar",65);
#if ARQ_TOUCH
        textLine("Acorda p/ alarme",80,gold);
#else
        textLine("Alarmes pausados",80,gold);
#endif
        textLine("3s: hibernar",96,cyan);break;
      case POWER_OFF:
        textLine("Salvar e parar?",32,white);
        textLine("Cancelar para voltar",54);textLine("Segure 3s e solte",72,cyan);
#if ARQ_TOUCH
        textLine("Liga ao conectar USB",90,gold);break;
#else
        textLine("Aguarde SALVO",90,gold);break;
#endif
      case VOL:textLine("Menos      Mais",48,cyan);textLine("Volume do iPhone",75);break;
      case DAILY:
        snprintf(b,sizeof b,"Pontos %d/12",extra.weekPoints);textLine(b,29);
        snprintf(b,sizeof b,"Foco %d/%d min",extra.history[0].focusMin,extra.goal);textLine(b,47);
        snprintf(b,sizeof b,"Vitorias %lu",(unsigned long)extra.wins);textLine(b,64);
        textLine(extra.weekly?"Bonus recebido":"12 pontos +10 moedas",83,gold);
        snprintf(b,sizeof b,"Selos %d/4",int(extra.badges&1)+int(extra.badges>>1&1)+int(extra.badges>>2&1)+int(extra.badges>>3&1));textLine(b,102,cyan);break;
      case DIAG:
#if ARQ_WEB
        snprintf(b,sizeof b,"RAM %lu KB",(unsigned long)ESP.getFreeHeap()/1024);textLine(b,32);
        // Pior caso das conexões HTTPS desde que ligou (RAM livre / maior bloco).
        {unsigned long f=online::httpsFree.load()/1024,k=online::httpsBlock.load()/1024;
        if(f)snprintf(b,sizeof b,"HTTPS min %lu/%lu KB",f,k);
        else snprintf(b,sizeof b,"HTTPS min -");
        textLine(b,49);}
#endif
        snprintf(b,sizeof b,"BLE %d dBm",int(phone::signalDb));textLine(phone::secure?b:"BLE offline",65);
        {const bool nvsError=saveFailed||moreError||configError||personaError||agendaError
#if ARQ_WEB
          ||fit::storeError
#endif
          ;
#ifdef ARDUINO_ARCH_ESP32
        // Entradas da NVS: só leitura, atualizada a cada 5 s enquanto a tela está aberta.
        static nvs_stats_t st={};static Tick nvsAt=0;static bool nvsRead=false;
        if(!nvsRead||n-nvsAt>=5000){if(nvs_get_stats(nullptr,&st)!=ESP_OK)st=nvs_stats_t{};nvsAt=n;nvsRead=true;}
        snprintf(b,sizeof b,"%s liv %u usa %u",nvsError?"Erro NVS":"NVS",unsigned(st.free_entries),unsigned(st.used_entries));
        textLine(b,81,gold);
#else
        textLine(nvsError?"Erro NVS":"NVS OK",81,gold);
#endif
        }
        #if ARQ_TOUCH
        batteryText(b,sizeof b);
        textLine(sound::worker?b:"Falha ES8311/I2S",100,cyan);
#else
        textLine(extra.portable?"Portatil":"Mesa",100,cyan);
#endif
        break;
      case CLOCK:clockCard(n);break;
      case POMODORO:focusCard(n);break;
      case CHRONO:
        if(watch.running)textLine("Volta: registrar",29,muted);
        timerText(watch.total);
        textLine(watch.running?"Em andamento":watch.total?"Em pausa":"Pronto",81,cyan);
        textLine("Em pausa: 3s zera",105,muted);break;
      case GYM:
        snprintf(b,sizeof b,"Serie %d / %lu",sessionSets,(unsigned long)pet.sets);textLine(b,29);
        timerText(assist.restLimit()-rest.total);
        textLine("+Serie e descanso",80,cyan);textLine("1s: salvar treino",101);break;
      case PLAYER:
        if(phone::ready){
          if(phone::hid){textLine("Controle de midia",36);textLine("Sem metadados",56,muted);}
          else{
            scroll(track.title[0]?track.title:"Sem titulo",36,n);scroll(track.artist,52,n);
            if(track.duration){
              g.fillRect(8,82,112,3,0x2104);
              g.fillRect(8,82,int(uint64_t(track.elapsed(n))*112/track.duration),3,cyan);
            }
            textLine(track.playing?"Tocando":"Em pausa",70,cyan);
          }
          textLine("Controle de musica",93);textLine("1s: faixa anterior",108,muted);
        }else{
          textLine(!phone::enabled?"BLE indisponivel":phone::secure?phone::progress():phone::linked()?"Conectando...":"Ajustes > Bluetooth",46);
          textLine(phone::name(),68,cyan);textLine("Inicio para voltar",102,muted);
        }break;
      case PAIR:
#if ARQ_BLE
        if(!phone::enabled){
          textLine(radioOnly?"Teste sem WiFi":"Escolha o modo",27);
          textLine("iPhone: musica",44,cyan);textLine("HID: controle",59);
          textLine("iPhone 1s: avisos",74,gold);
          textLine(queued!=radio::OFF?"Aguarde rede":phone::stage==12?"Erro ao iniciar":"Inicio para voltar",94,muted);
        }else{
          textLine(phone::name(),21,cyan);
          textLine(phone::reselect?"Trocando...":phone::progress(),33);
          snprintf(b,sizeof b,"N%d E%d U%d",int(phone::attempts),int(phone::stage),int(phone::lastStage));textLine(b,46,gold);
          snprintf(b,sizeof b,"G%d F%d C%d",phone::monitor?int(phone::gapCount):-1,int(phone::gapError),int(phone::encStatus));textLine(b,58,gold);
          snprintf(b,sizeof b,"S%d D%d",int(phone::securityCode),phone::statusCode());textLine(b,70,gold);
          snprintf(b,sizeof b,"A%d R%d X%d T%d",int(phone::advertising),int(phone::advRestarts),int(phone::advError),int(phone::ancsReady));textLine(b,82,cyan);
          textLine(phone::linked()?"Abrir musica":"Musica 1s: perfis",95);
          textLine("Musica 3s: apagar",110,muted);
        }
#else
        textLine("Sem BLE",55);
#endif
        break;
      case COUNTDOWN:
        textLine(assist.timer.running?"Em andamento":assist.timer.total?"Em pausa":"Iniciar 1s: +10 min",28,muted);
        timerText(assist.timerLimit()-assist.timer.total);
        textLine(assist.timer.running?"Pausar":assist.timer.total?"Retomar":"Iniciar",81,cyan);
        textLine("Em pausa: 3s zera",106,muted);break;
      case LAPS:
        if(!assist.lapCount)textLine("Sem voltas",48);
        else{
          snprintf(b,sizeof b,"Mais recente -%d",assist.index);textLine(b,27,muted);
          timerText(assist.lap[assist.index]);
          snprintf(b,sizeof b,"+ %03u ms",unsigned(assist.lap[assist.index]%1000));textLine(b,74,cyan);
        }
        textLine(assist.lapCount>1?"Proxima volta":"Voltar ao menu",105,muted);break;
#if ARQ_WEB
      case RITMO:case RITMO_TREINO:fit::draw(n);break;
#endif
      case WATER:{
#if ARQ_WEB
        if(fit::box.linked){
          snprintf(b,sizeof b,"%d ml",fit::plan.water);textLine(b,32,white,2);
          snprintf(b,sizeof b,"Meta %d ml",fit::plan.goal);textLine(b,55,cyan);
          int width=fit::plan.water>=fit::plan.goal?100:100*fit::plan.water/fit::plan.goal;
          g.fillRect(14,68,100,5,0x2104);if(width)g.fillRect(14,68,width,5,cyan);
          textLine("+250ml 1s: desfazer",88);textLine("Registro no Ritmo",106,muted);break;
        }
#endif
        snprintf(b,sizeof b,"%u ml",unsigned(cfg.cups*250));textLine(b,32,white,2);
        snprintf(b,sizeof b,"Meta %u ml",unsigned(cfg.waterGoal*250));textLine(b,55,cyan);
        int width=cfg.cups>=cfg.waterGoal?100:100*cfg.cups/cfg.waterGoal;
        g.fillRect(14,68,100,5,0x2104);if(width)g.fillRect(14,68,width,5,cyan);
        textLine("+250ml 1s: desfazer",88);
        textLine(synced?"Registro diario":"Sem data NTP",106,muted);break;}
      case ALARM:{
        int slot=assist.alarmSlot,step=assist.edit,t=step?assist.draft:cfg.alarm[slot];
        snprintf(b,sizeof b,"#%d  %s",slot+1,step==1?"Hora":step==2?"Minuto":cfg.active&(1<<slot)?"Ligado":"Desligado");textLine(b,28,cyan);
        snprintf(b,sizeof b,"%02d:%02d",t/60,t%60);textLine(b,44,white,3);
        textLine(step==2?"Ajuste os minutos":step?"Ajuste a hora":"Selecione o alarme",79);
        textLine(step==2?"Salvar 1s: +10 min":step?"Inicio cancela":"Segure Editar 1s",94,muted);
        if(!synced)textLine("Sem hora NTP",110,gold);break;}
      case OPTIONS:{
        const char *labels[]={"Foco","Descanso","Meta de agua","Lembrar de beber"};
        textLine(labels[cursor],30,cyan);
        if(!cursor)snprintf(b,sizeof b,"%d min",workLengths[cfg.work]);
        if(cursor==1)snprintf(b,sizeof b,"%d s",rests[cfg.rest]);
        if(cursor==2)snprintf(b,sizeof b,"%d ml",cfg.waterGoal*250);
        if(cursor==3)snprintf(b,sizeof b,"%d min",waterHours[cfg.reminder]);
        textLine(cursor==3 && !cfg.reminder?"Desligado":b,50,white,2);
        textLine("Toque para ajustar",85);textLine("Mudar 1s: salvar",104,muted);break;}
      case SHOW:
        portrait.paint(g,Mood(cursor),n,n%4600,life,pet.palette,seed,1+pet.xp/100);
        g.fillRoundRect(5,83,118,21,5,cardBlue);textLine(expressions[cursor],90,white);textLine("Proxima expressao",116,muted);break;
      case STORE:{
        snprintf(b,sizeof b,"%lu moedas",(unsigned long)life.coins);textLine(b,5,gold);
        Life preview=life;preview.gear=cursor;
        portrait.paint(g,DRY,n,0,preview,pet.palette,seed,1);
        textLine(gearNames[cursor],91);snprintf(b,sizeof b,"Comprar: %d moedas",prices[cursor]);
        textLine(life.owned&(1<<cursor)?"Equipar":b,108,cyan);break;}
      case JOURNAL:
        if(life.count){snprintf(b,sizeof b,"%d de %d",cursor+1,life.count);textLine(b,36,muted);textLine(diaryNames[life.log[cursor]],58,gold);}
        else textLine("Sem eventos",55);
        textLine(life.count>1?"Proximo ou menu":"Voltar ao menu",104,muted);break;
      case TROPHIES:trophy(cursor,false);break;
      case QUESTS:
        if(!synced){textLine("Aguardando hora",45);textLine("Conecte ao Wi-Fi",65,cyan);break;}
        snprintf(b,sizeof b,"Carinhos %d/3",life.affection);textLine(b,32);
        snprintf(b,sizeof b,"Series %d/5",life.reps);textLine(b,51);
        textLine(life.done&4?"Foco 1/1":"Foco 0/1",70);
        textLine("+3 moedas / +10 XP",101,gold);break;
      case STATUS:{
        if(!cursor){productivity();break;}
        if(cursor==2){
          textLine(life.role(pet),29,gold);
          snprintf(b,sizeof b,"Idade %lu dias",(unsigned long)life.age());textLine(life.day?b:"Idade sem data",46);
          snprintf(b,sizeof b,"Sequencia %lu",(unsigned long)life.streak);textLine(b,61);
          snprintf(b,sizeof b,"Moedas %lu",(unsigned long)life.coins);textLine(b,76);
          textLine(expressions[life.phase],92,cyan);textLine("Ver meta diaria",111,muted);break;
        }
        const char *names[]={"Energia","Alegria","Afeto"};
        int v[]={pet.energy,pet.joy,pet.bond};
        for(int j=0;j<3;j++){
          snprintf(b,sizeof b,"%s %d",names[j],v[j]);textLine(b,26+21*j);
          g.fillRect(14,36+21*j,100,4,0x2104);g.fillRect(14,36+21*j,v[j],4,cyan);
        }
        snprintf(b,sizeof b,"Nivel %lu  XP %lu",1ul+pet.xp/100,(unsigned long)pet.xp);textLine(b,92);
        if(saveFailed || configError)textLine("Falha na memoria",108,gold);
        else {snprintf(b,sizeof b,"Focos %lu",(unsigned long)pet.focus);textLine(b,108,muted);}break;}
      case SIZE_PICK:{
        const char *sizes[]={"Pequeno","Medio","Grande"};
        eyes(DRY,n);textLine(sizes[life.size],94);textLine("Mudar ou salvar",111);break;}
      case COLORS:{
        const char *names[]={"Dinamica","Ciano","Violeta","Menta"};
        eyes(DRY,n);textLine(names[pet.palette],94,tint(DRY,pet.palette));
        textLine("Mudar ou salvar",108);break;}
      default:break;
    }
  }
#if ARQ_WEB
  // Nas telas do Ritmo o aviso aparece primeiro como expressão do pet, depois como faixa.
  if(note && code<0 && (page==RITMO||page==RITMO_TREINO)&&!assist.pending&&!taskDue&&duration>=2000&&n-noticed<1200){
    g.fillScreen(0);eyes(reaction,n);
  }
#endif
  if(note && code<0){
    int y=page==FACE?100:105;
    g.fillRoundRect(2,y,124,14,4,cardBlue);scroll(message,y+3,n-noticed);
  }
  if(keys.b.down && !keys.chord && (page==CHRONO || page==POMODORO || page==COUNTDOWN || page==PAIR || page==GYM || page==HIBERNATE || page==POWER_OFF)){
    Tick d=n-keys.b.since;
    g.fillRect(0,124,d>=3000?128:d*128/3000,4,gold);
  }
  present();
}
}
inline void appBegin(){
  using namespace ui;
  wakeGate(); // may go back to deep sleep before any peripheral starts
#if ARQ_TOUCH
  boardBegin();
#else
  pinMode(KEY_A,INPUT_PULLUP);pinMode(KEY_B,INPUT_PULLUP);
#if ARQ_LED
  pinMode(11,OUTPUT);digitalWrite(11,LOW);
#endif
  SPI.begin(CLK_PIN,-1,MOSI_PIN,CS_PIN);
  lcd.initR(INITR_144GREENTAB);lcd.setRotation(0);lcd.fillScreen(0);
#endif
  if(!g.getBuffer()){lcd.print("Sem RAM");return;}
  g.setTextWrap(false);load();
#if ARQ_BATTERY && defined(ARDUINO_ARCH_ESP32)
  pinMode(ARQ_BATTERY_PIN,INPUT);
  analogSetPinAttenuation(ARQ_BATTERY_PIN,ADC_11db);
#endif
#if ARQ_BATTERY
  battery.divisorMilli=int(ARQ_BATTERY_DIVISOR*1000);
  battery.grace=!batterySleep;batterySleep=false;
#endif
  if(nv)powerAuto=memory.getUChar("powerAuto",0)!=0;
  batterySample(millis());
  if(powerAuto&&battery.valid)extra.portable=battery.onBattery();
#if ARQ_WEB
  fit::begin();
  setenv("TZ","BRT3",1);tzset();setupPortal();
#if ARQ_TOUCH
  int bx=0,by=0;
  radioOnly=point(bx,by)==ft6336::DOWN && bx>=240 && by>=60 && by<120;
  finger.ignore=radioOnly;
#else
  radioOnly=!digitalRead(KEY_B);
#endif
  if(radioOnly){
    onlineMode=false;WiFi.mode(WIFI_OFF);page=PAIR;
#if !ARQ_TOUCH
    while(!digitalRead(KEY_B) && millis()<3500)delay(10);
#endif
  }else{
#if ARQ_BLE
    // Keep advertising opt-in on new units. Reopen the saved service for bonded phones.
    phone::wantsNotices=extra.notify!=0;
    prepared=phone::prepare();
    if(prepared){
      remembered=nv?memory.getUChar("bleMode",0):0;
      auto mode=radio::saved(remembered,NimBLEDevice::getNumBonds());
      if(mode!=radio::OFF){phone::begin(mode);prepared=false;}
    }
    radioBoot=millis();
    wifiPending=phone::enabled;
    if(wifiPending)onlineMode=false;
    else
#endif
    networkBegin();
  }
#endif
  seed^=micros();lastMinute=saveAt=millis();resumeAll(lastMinute);
#if ARQ_TOUCH
  unsigned prefs=nv?memory.getUInt("screen1",300100):300100;
  surfaceLoad();
  unsigned seconds=prefs/1000,percent=prefs%1000;
  if(seconds==30 || seconds==60 || seconds==120 || seconds==300)finger.timeout=seconds;
  if(percent>=10 && percent<=100)finger.brightness=percent;
  finger.wake(lastMinute);light(finger.light);
  finger.automatic=!nv || memory.getBool("autoDim",true);
  faceColor=tint(DRY,pet.palette);
#endif
}
inline void appTick(){
  using namespace ui;
  if(parked){delay(100);return;}
  if(!g.getBuffer()){delay(100);return;}
  Tick n=millis();
#if ARQ_WEB
#if ARQ_BLE
  if(wifiPending){
    if(onlineMode || radioOnly)wifiPending=false;
    else if((page==PORTAL && !phone::linked()) || radio::wifiDue(n-radioBoot,phone::linked(),phone::secure,n-phone::connectedAt)){
      wifiPending=false;networkBegin();
    }
  }
#endif
  fit::tick(n);networkTick(n);n=millis();online::tick(n);
#endif
  if(page==GAMES && (taskDue || assist.pending || phone::pin>=0))game.pause(n-gameTick);
  gameTick=n;
  training.update(n);pauseClock.update(n);
  if(pauseClock.finished(breakLimit)){if(!focus.running)focus.toggle(n);bell("Hora de focar",n);}
  watch.update(n);focus.update(n);rest.update(n);
  uint32_t oldLevel=pet.xp/100;uint8_t done=life.done;
  bool finishedFocus=focus.finished(assist.focusLimit());
  if(finishedFocus){
    persona.study(hour);personaDirty=true;
    extra.history[0].focusMin+=workLengths[cfg.work];extra.weekPoints+=2;moreDirty=true;
    if(extra.autoCycle){cycle++;breakLimit=cycle%4?300000:900000;pauseClock.toggle(n);}
    life.study(pet);dirty=true;bell("Foco feito! +25 XP",n);
  }
  if(rest.finished(assist.restLimit()))bell("Bora, sem moleza!",n);
#if ARQ_LED && !ARQ_TOUCH
  if(assist.pending)digitalWrite(11,(n/500)%2?HIGH:LOW);
  else if(n-ledAt>900)digitalWrite(11,LOW);
#endif
  if(n-clockAt>=1000){
#if ARQ_WEB
    unsigned heapNow=ESP.getFreeHeap();
    if(heapNow<minHeap)minHeap=heapNow;
#endif
    int rssi=phone::signalDb;
    if(phone::secure && rssi<-5 && rssi>-56 && !closeBy){
      closeBy=true;if(page==FACE && n-noticed>=duration)notice("Chegou pertinho!",SWEET,n);
    }
    if(!phone::secure || rssi<-75)closeBy=false;
    clockAt=n;bool connected=WiFi.status()==WL_CONNECTED;
    if(connected && !wifi)configTime(UTC_OFFSET,0,"pool.ntp.org","time.google.com");
    wifi=connected;
    time_t t=time(nullptr);struct tm local;
    taskDue=agenda.due(t);
    if(t>1700000000 && localtime_r(&t,&local)){
      if(persona.date(uint32_t((t+UTC_OFFSET)/86400),uint32_t(local.tm_year*12+local.tm_mon)))personaDirty=true;
      hour=local.tm_hour;minuteOfHour=local.tm_min;weekdayIndex=local.tm_wday;
      if(page==FACE && n>5000 && !life.sleeping(hour) && lastCelebrate!=unsigned(local.tm_yday+1)){
        lastCelebrate=local.tm_yday+1;
        if(local.tm_mon==11 && local.tm_mday==25)notice("Feliz Natal!",STAR,n,7000);
        else if(local.tm_mon==0 && local.tm_mday==1)notice("Feliz Ano Novo!",STAR,n,7000);
        else if(local.tm_mon==3 && local.tm_mday==1)notice("Bug? Primeiro de abril!",FUN,n,6000);
        else if(extra.observed>=30 && extra.favorite()==hour/4)notice("Nosso horario!",HAPPY,n,4000);
      }
      strftime(dateText,sizeof dateText,"%d/%m/%Y",&local);
      if(extra.history[0].day!=uint32_t((t+UTC_OFFSET)/86400)){
        extra.date(uint32_t((t+UTC_OFFSET)/86400));moreDirty=true;
      }
#if ARQ_TOUCH
      sound::quiet=life.sleeping(hour);
      dayNotices(n,t,local);
#endif
      assist.date(uint32_t((t+UTC_OFFSET)/86400),hour*60+minuteOfHour);
      if(!synced && life.lastSeen && t>life.lastSeen+28800){
#if ARQ_TOUCH
        missed=true;
#endif
        life.entry(RETURNED);notice("Olha quem voltou!",SWEET,n);
      }
      synced=true;
      if(life.calendar(uint32_t((t+UTC_OFFSET)/86400))){dirty=true;done=0;}
      life.lastSeen=uint32_t(t);
    }
  }
  personaTick(n);
  if(n-lastMinute>=60000){
    lastMinute+=60000;
    bool sleep=life.sleeping(hour);
    persona.minute(sleep || focus.running || rest.running);personaDirty=true;
    pet.minute(focus.running,sleep);
    life.minute(pet,focus.running || rest.running,sleep,dice(),extra.sarcasm);dirty=true;
    if(page==FACE && visit==HOME_FACE && !sleep && !focus.running && !phone::snapshot().playing &&
        n-speechAt>=300000 && n-noticed>=duration && dice()%3==0){
      auto m=life.mood(pet,hour,false,false);
      notice(life.say(m,dice()),m,n,3600);speechAt=n;
    }
  }
  assist.tick(n,life.sleeping(hour));
  if(extra.history[0].cups!=cfg.cups){extra.history[0].cups=cfg.cups;moreDirty=true;}
  if(n-saveAt>=600000)commit(n);
  phone::wantsNotices=extra.notify!=0;
  int notification=phone::takeAlert();
#if ARQ_TOUCH
  if(extra.notify && notification>=0){
    strcpy(bulletin,notification==1?"Ligacao iPhone":notification==2?"Chamada perdida":"Aviso no iPhone");
    visualDirty=true;
  }
#endif
  if(extra.notify && notification>=0)notice(notification==1?"Ligacao iPhone":notification==2?"Chamada perdida":"Aviso no iPhone",SURPRISE,n);
  int bonus=extra.weeklyBonus();
  if(bonus){life.coins+=bonus;moreDirty=dirty=true;notice("Bonus semanal!",STAR,n);}
  uint8_t unlock=(extra.wins>=1)|((extra.wins>=25)<<1)|((extra.history[0].focusMin>=extra.goal)<<2)|((extra.unlocked==15)<<3);
  if(unlock&~extra.badges){extra.badges|=unlock;life.coins+=2;dirty=moreDirty=true;}
#if ARQ_TOUCH
  surfaceTick(n);
  if(page!=FACE || tab!=PET_TAB || surfaceMode() || taskDue || assist.pending || phone::pin>=0 || clearing)visit=HOME_FACE;
  if(!finger.light)visit=HOME_FACE;
  static int ringing=-1;
  int alert=phone::pin>=0 || clearing?-1:assist.pending?assist.first():taskDue?sceneId():-1;
  Event event=readFinger(n);
  if(alert>=0 && alert!=ringing){
    finger.wake(n); // a luz sobe gradualmente em readFinger

    if(alert<400)sound::play(sound::RING);
    else if(agenda.items[0].tune<2)
      sound::play(agenda.items[0].tune?sound::DROPS:sound::BLOOM);
  }
  else if(event!=NONE && event!=RESET &&
          !(page==FACE && tab==PET_TAB && event==B && sceneId()==FACE))sound::play(sound::CLICK);
  ringing=alert;
  action(event,n);

#else
  action(keys.read(!digitalRead(KEY_A),!digitalRead(KEY_B),n),n);
#endif
#if ARQ_BLE
  phone::inMenu=page==PAIR;
  if(page!=PAIR)queued=radio::OFF;
  if(prepared && !phone::enabled && page!=PAIR && n-radioBoot>=180000){
    if(NimBLEDevice::deinit(true))prepared=false;
  }
  if(queued!=radio::OFF && !phone::enabled
#if ARQ_WEB
     && !fetchBusy && !busyWeb(n)
#endif
  ){
    freeFrame();prepared=false;
    phone::begin(queued);queued=radio::OFF;
  }
  if(nv && phone::secure && remembered!=int(phone::profile)){
    if(memory.putUChar("bleMode",phone::profile)!=1)notice("Perfil nao salvo",DRY,n);
    remembered=phone::profile;
  }
#endif
  bool connected=phone::secure;
  if(wasConnected!=connected){
    wasConnected=connected;
    notice(connected?"Oi, iPhone!":"Perdi o sinal",connected?HAPPY:SAD,n);
  }
  uint8_t previousBadges=life.badges;
  bool badge=life.badgesFor(pet);
  if(badge && (page==FACE || page==POMODORO)){
    for(int i=0;i<8;i++)if((life.badges & ~previousBadges)&(1<<i)){awardId=i;break;}
    awardAt=n;
  }
  if(awardId>=0 && n-noticed<duration)awardAt=n;
  else if(awardId>=0 && n-awardAt>=2800)awardId=-1;
  bool grown=pet.xp/100>oldLevel;
  if(done!=life.done && !finishedFocus)notice("Missao! +3 moedas",PROUD,n);
  if(grown){life.entry(GROW);notice("Subi de nivel!",STAR,n);}
#if ARQ_TOUCH
  if((grown || badge) && !taskDue && !assist.pending)sound::play(sound::JOY);
#endif
  if(grown || badge || done!=life.done || finishedFocus || bonus){
    dirty=true;commit(n);
  }
  if(ending){finishPower(n);return;}
  batteryTick(n);
#if ARQ_WEB
  // Treino em andamento, código de vínculo ou fila sendo enviada seguram a hibernação noturna.
  if(!fit::holdNight(n))checkNight(n);
#else
  checkNight(n);
#endif
  if(parked)return;
  if(clearing && n-lastInput>12000)clearing=false;
  if(page==MENU && n-lastInput>=30000)page=FACE;
#if ARQ_TOUCH
  if(!finger.light){conserve(n);doze(n,n-finger.last>=900000?45:20);return;}
  if(!finger.down && !taskDue && !assist.pending && phone::pin<0 && page==FACE &&
     finger.automatic && n-finger.last>=30000 && n-lastFrame<170){delay(6);return;}
#endif
  bool onFace=page==FACE && !assist.pending && !taskDue && phone::pin<0;
  Tick interval=onFace?(life.sleeping(hour)?200u:extra.portable?100u:50u):40u;
  if(n-lastFrame>=interval){
    lastFrame=n;
    Tick start=millis();draw(n);
    Tick cost=millis()-start;
    if(cost>slowestFrame)slowestFrame=cost;
  }
  conserve(n);
  delay(1);
}

