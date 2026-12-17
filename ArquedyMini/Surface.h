#pragma once
// Full-width views use the TFT directly. Keep the indexed pet canvas for legacy screens.
void controls(bool);
void freeFrame();
void action(Event,Tick);
void notice(const char*,Mood,Tick,Tick);
int sceneId();
enum Overlay { CLOSED, INBOX, SETTINGS, SAVER };
Overlay overlay=CLOSED;
int grid=0,offsetList=0,theme=0,vol=60;
bool historyView=false,missed=false,visualDirty=true,settingsError=false;
Tick visualAt=0;
uint32_t lastSummary=0;
int batteryMv=0,trend=0;
char preview[48]={},bulletin[45]={};
Tick previewAt=0;
bool previewing=false;
const uint16_t backgrounds[]={0x0884,0x1807,0x0023};
const uint16_t highlights[]={0x56fc,0xf4be,0x8fae};
const uint16_t panels[]={0x1169,0x312b,0x0986};
const Screen shortcuts[]={TASK_LIST,DISPLAY_PREFS,POMODORO,CLOCK,PORTAL,ENERGY,
  CHRONO,COUNTDOWN,ALARM,WATER,GYM,LAPS,
  PLAYER,VOL,PAIR,LOCAL_WEATHER,FOOTBALL,HEADLINES,
  STATUS,QUESTS,TROPHIES,STORE,JOURNAL,DAILY,
  GAMES,COLORS,SIZE_PICK,SHOW,STYLES,OPTIONS,
  DIAG,HIBERNATE,POWER_OFF};
static_assert(sizeof shortcuts/sizeof *shortcuts==COUNT-CLOCK,"grid coverage");
const char *gridNames[]={"Essenciais","Rotina","Conexoes","Progresso","Personalizar","Sistema"};
void surfaceLoad(){
  if(!nv)return;
  theme=memory.getUChar("skin",0)%3;
  vol=memory.getUChar("speaker",60);
  if(vol>100)vol=60;
  sound::volume=vol;
  lastSummary=memory.getUInt("dayBrief",0);
}
void batteryText(char *b,size_t size){
  if(batteryMv<2500 || batteryMv>4500)snprintf(b,size,"BAT sem leitura");
  else snprintf(b,size,"BAT %d.%02d V %s",batteryMv/1000,batteryMv%1000/10,
                trend>0?"subindo":trend<0?"caindo":"");
}
void flashInfo(const char *line,Tick n){
  snprintf(preview,sizeof preview,"%s",line);
  previewing=true;previewAt=n;finger.wake(n);light(finger.light);
  if(finger.down)finger.ignore=true;
  visualDirty=true;
}
void dayNotices(Tick n,time_t t,const struct tm &local){
  if(taskDue || assist.pending || phone::pin>=0 || clearing || previewing)return;
  static Tick failedAt=0;
  if(failedAt && n-failedAt<60000)return;
  int i=agenda.early(t);
  if(i>=0){
    Agenda next=agenda;
    next.items[i].warned=true;
    if(saveAgenda(next)){
      auto &item=agenda.items[i];
      char line[48];snprintf(line,sizeof line,"Em %ld min: %.30s",long((item.due-t+59)/60),item.title);
      flashInfo(line,n);
      if(item.tune!=2)sound::play(item.tune?sound::DROPS:sound::BLOOM);
    }else failedAt=n;
    return;
  }
  uint32_t today=Agenda::date(t);
  if(!life.sleeping(local.tm_hour) && lastSummary!=today && page==FACE && n>5000){
    lastSummary=today;
    if(nv)memory.putUInt("dayBrief",today);
    char line[48];
    if(agenda.today(t)){
      uint32_t minutes=(agenda.items[0].due-10800)%86400/60;
      snprintf(line,sizeof line,"Hoje: %d | %02u:%02u %.24s",agenda.today(t),unsigned(minutes/60),unsigned(minutes%60),agenda.items[0].title);
    }
    else strcpy(line,"Bom dia! Agenda livre");
    flashInfo(line,n);
  }
}
void surfaceTick(Tick n){
  static Tick sampled=0,baselineAt=0;
  static int baseline=0;
  if(!sampled || n-sampled>=30000){
    sampled=n;int sum=0;
    for(int i=0;i<8;i++)sum+=analogReadMilliVolts(9);
    batteryMv=sum/4; // BAT_ADC = BAT+ / 2
    if(!baseline || n-baselineAt>=180000){
      int change=batteryMv-baseline;
      trend=!baseline?0:change>35?1:change< -35?-1:0;
      baseline=batteryMv;baselineAt=n;
    }
  }
  static bool greeted=false;
  if(!greeted && hour>=0){
    if(n<20000 && !taskDue && !assist.pending && !previewing)sound::play(sound::START);
    greeted=true;
  }
  static bool sleepy=false;
  bool idle=finger.automatic && n-finger.last>=30000 && page==FACE;
  if(idle && finger.light && !sleepy && !focus.running && !taskDue && !assist.pending)sound::play(sound::RESTING);
  sleepy=idle;
  if(missed && !finger.down){
    missed=false;
    if(!life.sleeping(hour) && page==FACE && !taskDue && !assist.pending){
      notice("Senti saudade!",LOVE_EYES,n,4800);sound::play(sound::MISS);
    }
  }
  if(previewing && (n-previewAt>=8000 || taskDue || assist.pending || phone::pin>=0))previewing=false;
  if(page!=FACE || taskDue || assist.pending || phone::pin>=0 || clearing)overlay=CLOSED;
  else if(idle && !previewing && !focus.running && n-finger.last>=180000 && finger.light)overlay=SAVER;
  if(overlay==SAVER && (!idle || previewing)){
    overlay=CLOSED;if(finger.down)finger.ignore=true;
  }
}
int surfaceMode(){
  if(phone::pin>=0 || clearing || taskDue || assist.pending)return 0;
  if(previewing)return 6;
  if(page==MENU)return 1;
  if(page==DISPLAY_PREFS || overlay==SETTINGS)return 2;
  if(overlay==INBOX)return 3;
  if(overlay==SAVER)return 4;
  return 0;
}
void exitSurface(){
  overlay=CLOSED;page=FACE;tab=PET_TAB;previewing=false;duration=0;visualDirty=true;
}
bool surfaceInput(int scene,Finger::Command cmd,bool pressed,int x,Tick n){
  static bool tracking=false;
  if(finger.ignore){tracking=false;return surfaceMode()!=0;}
  int mode=surfaceMode();
  if(!mode && scene!=FACE){tracking=false;return false;}
  if(pressed){
    tracking=!finger.ignore;
    if(mode==2 && tracking && finger.y>=38 && finger.y<137){
      int pos=x<24?0:x>296?272:x-24;
      if(finger.y<88){finger.setSlider(pos);finger.wake(n);light(finger.light);}
      else {vol=(pos*100+136)/272;sound::volume=vol;}
      visualDirty=true;
    }
    return mode!=0;
  }
  if(finger.down || !tracking)return mode!=0;
  tracking=false;
  if(finger.context!=scene || finger.ignore)return true;
  int sx=finger.x,sy=finger.y;
  bool tap=abs(finger.dx)<26 && abs(finger.dy)<26;
  if(!mode){
    if(sy<75 && finger.dy>=45 && finger.dy>abs(finger.dx)){
      overlay=INBOX;historyView=false;offsetList=0;visualDirty=true;return true;
    }
    return false;
  }
  visualDirty=true;
  if(mode==6){previewing=false;return true;}
  if(mode==4){exitSurface();return true;}
  if(sy<38 && tap && sx>256){exitSurface();return true;}
  if(mode==1){
    if(!tap){
      int delta=abs(finger.dx)>abs(finger.dy)?finger.dx:finger.dy;
      if(abs(delta)>=32)grid=(grid+(delta<0?1:5))%6;
    }else if(sy>=198){
      if(sx<100)grid=(grid+5)%6;
      else if(sx>220)grid=(grid+1)%6;
      else exitSurface();
    }else if(sy>=38){
      int i=grid*6+(sy-38)/53*2+sx/160;
      if(i<int(sizeof shortcuts/sizeof *shortcuts) && sy<197){
        selected=shortcuts[i];action(B,n);
      }
    }
  }else if(mode==2){
    if(sy>=38 && sy<137){
      settingsError=!nv || !memory.putUInt("screen1",finger.timeout*1000+finger.brightness) ||
                    !memory.putUChar("speaker",vol);
      if(sy>=88)sound::play(sound::JOY);
    }else if(tap && sy>=140 && sy<183){
      if(sx<160){
        finger.timeout=finger.timeout==30?60:finger.timeout==60?120:finger.timeout==120?300:30;
        settingsError=!nv || !memory.putUInt("screen1",finger.timeout*1000+finger.brightness);
      }else{theme=(theme+1)%3;settingsError=!nv || !memory.putUChar("skin",theme);}
    }else if(tap && sy>=185){
      if(sx<160){finger.automatic=!finger.automatic;settingsError=!nv || !memory.putBool("autoDim",finger.automatic);}
      else exitSurface();
    }
  }else if(mode==3){
    int total=historyView?agenda.finished:agenda.count;
    if(!tap){
      if(finger.dy< -30 && offsetList+3<total)offsetList+=3;
      if(finger.dy>30 && offsetList>=3)offsetList-=3;
    }else if(sy>=191){
      if(sx<106){historyView=!historyView;offsetList=0;}
      else if(sx<214)overlay=SETTINGS;
      else offsetList=offsetList+3<total?offsetList+3:0;
    }
  }
  return true;
}
void nativeText(int x,int y,const char *s,uint16_t color,int size=1){
  lcd.setCursor(x,y);lcd.setTextColor(color);lcd.setTextSize(size);lcd.print(s);
}
void symbol(Screen k,int x,int y,uint16_t c){
  if(k==CLOCK || k==CHRONO || k==POMODORO || k==COUNTDOWN || k==ALARM){
    lcd.drawCircle(x,y,10,c);lcd.drawLine(x,y,x,y-7,c);lcd.drawLine(x,y,x+5,y+3,c);
  }else if(k==TASK_LIST || k==QUESTS || k==JOURNAL || k==DAILY){
    lcd.drawRoundRect(x-9,y-11,18,22,3,c);
    for(int j=-6;j<=6;j+=6)lcd.drawFastHLine(x-5,y+j,10,c);
  }else if(k==ENERGY || k==POWER_OFF || k==HIBERNATE){
    lcd.drawRoundRect(x-10,y-6,20,13,3,c);lcd.fillRect(x-7,y-3,10,7,c);lcd.fillRect(x+10,y-2,3,5,c);
  }else if(k==DISPLAY_PREFS || k==LOCAL_WEATHER || k==COLORS){
    lcd.fillCircle(x,y,5,c);
    for(int j=0;j<8;j++){float a=j*0.7854f;lcd.drawLine(x+8*cosf(a),y+8*sinf(a),x+12*cosf(a),y+12*sinf(a),c);}
  }else if(k==PORTAL || k==PAIR || k==DIAG){
    for(int j=0;j<4;j++)lcd.fillRoundRect(x-10+6*j,y+5-j*5,4,6+j*5,1,c);
  }else if(k==GYM || k==LAPS){
    lcd.fillRect(x-10,y-1,20,3,c);
    for(int d=-1;d<=1;d+=2)lcd.fillRoundRect(x+7*d-2,y-8,5,17,2,c);
  }else if(k==FOOTBALL || k==STATUS || k==TROPHIES){
    lcd.drawCircle(x,y-3,8,c);lcd.fillRect(x-1,y+5,3,5,c);lcd.fillRect(x-7,y+9,15,2,c);
  }else if(k==WATER){
    lcd.fillTriangle(x,y-12,x-7,y+2,x+7,y+2,c);lcd.fillCircle(x,y+3,7,c);
  }else if(k==OPTIONS || k==SIZE_PICK || k==HEADLINES){
    for(int j=-1;j<=1;j++){lcd.drawFastHLine(x-10,y+j*7,21,c);lcd.fillCircle(x+j*5,y+j*7,3,c);}
  }else if(k==VOL || k==PLAYER){
    lcd.fillTriangle(x-9,y,x+3,y-9,x+3,y+9,c);lcd.drawFastVLine(x+7,y-5,11,c);
  }else{
    lcd.drawRoundRect(x-11,y-9,23,19,7,c);
    lcd.fillCircle(x-4,y,2,c);lcd.fillCircle(x+4,y,2,c);
  }
}
bool surfaceDraw(Tick n){
  static int lastMode=0,lastGrid=-1,lastTheme=-1;
  static uint32_t rev=0;
  static bool linked=false,connected=false;
  int mode=surfaceMode();
  if(!mode){
    if(lastMode){lcd.fillScreen(0);freeFrame();controls(true);lastMode=0;}
    return false;
  }
  bool fresh=lastMode!=mode || lastGrid!=grid || theme!=lastTheme;
  // Reveal each row on consecutive frames, without blocking input or TLS.
  static int rows=3;
  if(mode==1 && fresh)rows=0;
  bool reveal=mode==1 && rows<3;
  if(!reveal && !fresh && !visualDirty && rev==agenda.revision && linked==phone::secure && connected==wifi &&
     n-visualAt<(mode==4?1000u:30000u))return true;
  rev=agenda.revision;linked=phone::secure;connected=wifi;
  visualAt=n;lastMode=mode;lastGrid=grid;lastTheme=theme;visualDirty=false;
  uint16_t bg=backgrounds[theme],accent=highlights[theme],card=panels[theme];
  lcd.setTextWrap(false);rgb(0);
  if(fresh)lcd.fillScreen(bg);
  char b[55];
  if(mode==4){
    static int old=-2;
    if(fresh || old!=minuteOfHour){
      old=minuteOfHour;lcd.fillScreen(0);
      if(hour<0)strcpy(b,"--:--");else snprintf(b,sizeof b,"%02d:%02d",hour,minuteOfHour);
      nativeText(68,80,b,accent,6);nativeText(97,154,dateText,muted,2);
    }
    return true;
  }
  lcd.fillRect(0,0,320,37,bg);
  nativeText(12,11,mode==1?gridNames[grid]:mode==2?"Tela e som":mode==6?"Aviso":historyView?"Concluidas":"Central",accent,2);
  nativeText(185,14,wifi?"WiFi":"----",wifi?accent:muted);
  nativeText(221,14,phone::secure?"BT":"--",linked?accent:muted);
  nativeText(279,10,"X",white,2);
  if(mode==1){
    int first=reveal?2*rows++:0;
    for(int i=first;i<(reveal?first+2:6);i++){
      int j=grid*6+i,x=5+160*(i%2),y=39+53*(i/2);
      if(j>=int(sizeof shortcuts/sizeof *shortcuts))break;
      Screen k=shortcuts[j];
      lcd.fillRoundRect(x,y,150,48,10,card);symbol(k,x+21,y+24,accent);
      nativeText(x+40,y+20,items[k],white);
    }
    nativeText(17,210,"<",accent,2);nativeText(266,210,">",accent,2);
    nativeText(123,207,"Inicio",white,2);
    for(int i=0;i<6;i++)lcd.fillCircle(125+i*14,232,i==grid?3:2,i==grid?accent:muted);
  }else if(mode==2){
    for(int i=0;i<2;i++){
      int y=39+50*i,v=i?vol:finger.brightness;
      lcd.fillRect(0,y,320,49,bg);
      snprintf(b,sizeof b,"%s   %d%%",i?"Som local":"Brilho",v);
      nativeText(19,y,b,white,2);
      int px=24+272*(i?v*9:(v-10)*10)/900;
      lcd.fillRoundRect(24,y+27,272,6,3,card);
      if(px>24)lcd.fillRect(24,y+27,px-24,6,accent);
      lcd.fillCircle(px,y+30,8,accent);
    }
    const char *names[]={"Oceano","Orquidea","Floresta"};
    snprintf(b,sizeof b,"%d s",finger.timeout);
    const char *labels[]={b,names[theme],finger.automatic?"Auto ON":"Auto OFF","Inicio"};
    for(int i=0;i<4;i++){
      int x=6+157*(i%2),y=140+42*(i/2);
      lcd.fillRoundRect(x,y,151,38,9,card);nativeText(x+14,y+11,labels[i],accent,2);
    }
    batteryText(b,sizeof b);lcd.fillRect(0,222,320,18,bg);
    nativeText(14,226,settingsError?"Falha ao salvar":b,muted);
    if(life.sleeping(hour))nativeText(214,226,"Noite: mudo",gold);
  }else{
    int total=historyView?agenda.finished:agenda.count;
    if(offsetList>=total)offsetList=0;
    lcd.fillRect(0,38,320,202,bg);
    if(mode==6){
      nativeText(14,60,preview,white);
      nativeText(14,91,"Toque para fechar",muted,2);return true;
    }
    snprintf(b,sizeof b,"%d hoje ou vencidas  |  %d na fila",hour<0?0:agenda.today(time(nullptr)),agenda.count);
    nativeText(12,40,hour<0?"Ajuste o relogio":b,muted);
    for(int i=offsetList;i<total && i<offsetList+3;i++){
      int y=54+45*(i-offsetList);
      time_t t=historyView?agenda.history[i].at:agenda.items[i].due;
      struct tm tm={};localtime_r(&t,&tm);
      lcd.fillRoundRect(6,y,308,41,9,card);
      strftime(b,sizeof b,"%d/%m  %H:%M",&tm);nativeText(16,y+7,b,accent);
      if(!historyView){
        int p=agenda.items[i].priority;
        nativeText(120,y+7,p==2?"ALTA":p?"NORMAL":"BAIXA",p==2?gold:muted);
        if(t<time(nullptr))nativeText(220,y+7,"ATRASADA",gold);
      }
      nativeText(16,y+23,historyView?agenda.history[i].title:agenda.items[i].title,white);
    }
    if(!total)nativeText(17,92,historyView?"Sem conclusoes":"Agenda livre",white,2);
    nativeText(12,191,bulletin,muted);
    nativeText(10,213,historyView?"Agenda":"Feitas",accent,2);
    nativeText(123,213,"Ajustes",white,2);nativeText(255,213,"Mais",accent,2);
  }
  return true;
}
