#pragma once
#include "Night.h"
constexpr unsigned naps[]={30,60,120,240,480};
bool ending=false,parked=false;
Tick sleptMs=0; // time spent in hibernation, measured by the RTC on the way back
#if defined(ARDUINO_ARCH_ESP32) && ARQ_TOUCH
// RTC memory survives deep sleep and is cleared by power-on and reset.
enum SleepKind : uint8_t { AWAKE=0, NAPPING=1, SWITCHED_OFF=2 };
RTC_DATA_ATTR uint8_t sleepKind=AWAKE;
RTC_DATA_ATTR int64_t sleptFrom=0;
RTC_DATA_ATTR int32_t offLast=0;
RTC_DATA_ATTR uint16_t offChecks=0;
constexpr uint64_t offPoll=20; // seconds between battery checks while switched off
int64_t wallUs(){timeval tv;gettimeofday(&tv,nullptr);return int64_t(tv.tv_sec)*1000000+tv.tv_usec;}
int batteryNow(){
  int sum=0;
  for(int i=0;i<16;i++)sum+=analogReadMilliVolts(9);
  return sum/8; // BAT_ADC = BAT+ / 2
}
#endif
// Runs first in setup(). The board has no VBUS sense pin: USB is noticed because the
// TP4054 starts charging and BAT+ jumps between two checks.
void wakeGate(){
#if defined(ARDUINO_ARCH_ESP32) && ARQ_TOUCH
  auto cause=esp_sleep_get_wakeup_cause();
  if(sleepKind==NAPPING && (cause==ESP_SLEEP_WAKEUP_TIMER || cause==ESP_SLEEP_WAKEUP_EXT0)){
    int64_t d=wallUs()-sleptFrom;
    if(d>0 && d<int64_t(86400)*1000000)sleptMs=Tick(d/1000);
    rtc_gpio_deinit(GPIO_NUM_17); // ext0 left the touch INT pad on the RTC mux
  }
  if(sleepKind==SWITCHED_OFF && cause==ESP_SLEEP_WAKEUP_TIMER){
    int mv=batteryNow(),step=offChecks<3?70:40; // the cell still recovers right after the load stops
    bool plugged=mv-offLast>=step;
    if(plugged){delay(300);mv=batteryNow();plugged=mv-offLast>=step;}
    if(!plugged){
      offLast=mv;if(offChecks<1000)offChecks++;
      esp_sleep_enable_timer_wakeup(offPoll*1000000ULL);
      esp_deep_sleep_start();
    }
  }
  sleepKind=AWAKE;
#endif
}
Watch *clocks[]={&watch,&assist.timer,&focus,&pauseClock,&training,&rest};
struct Resume {
  uint32_t petSeq,plusSeq,settingsSeq;
  Tick totals[6],laps[5],alarms[3],waterAge,snoozeAge,limit,minuteAge;
  int sets,rounds,count;
  uint8_t running,delayed,pending;
  uint16_t crc;
  uint16_t sum()const{
    auto bytes=reinterpret_cast<const uint8_t*>(this);
    uint16_t v=0xffff;
    for(size_t i=0;i<offsetof(Resume,crc);++i){
      v^=uint16_t(bytes[i])<<8;
      for(int bit=0;bit<8;++bit)v=uint16_t((v<<1)^((v&0x8000)?0x1021:0));
    }
    return v;
  }
};
bool saveAll(Tick n){
  if(!nv)return false;
  dirty=moreDirty=assist.changed=true;commit(n);
  if(personaDirty || personaError || dirty || moreDirty || assist.changed || saveFailed || moreError || configError)return false;
  Resume r={},check={};
  r.petSeq=state.seq;r.plusSeq=extra.seq;r.settingsSeq=cfg.seq;
  for(int i=0;i<6;i++){
    r.totals[i]=clocks[i]->total;
    if(clocks[i]->running)r.running|=1<<i;
  }
  memcpy(r.laps,assist.lap,sizeof r.laps);
  memcpy(r.alarms,assist.lastAlarm,sizeof r.alarms);
  r.count=assist.lapCount;r.rounds=cycle;r.sets=sessionSets;r.limit=breakLimit;
  r.waterAge=n-assist.waterAt;r.snoozeAge=n-assist.snoozeAt;r.minuteAge=n-lastMinute;
  r.pending=assist.pending;r.delayed=assist.delayed;r.crc=r.sum();
  return memory.putBytes("resume1",&r,sizeof r)==sizeof r &&
    memory.getBytes("resume1",&check,sizeof check)==sizeof check &&
    !memcmp(&r,&check,sizeof r) && check.sum()==check.crc;
}
void resumeAll(Tick n){
  Resume r={};
  if(!nv || memory.getBytesLength("resume1")!=sizeof r ||
     memory.getBytes("resume1",&r,sizeof r)!=sizeof r || r.sum()!=r.crc ||
     state.seq!=r.petSeq || extra.seq!=r.plusSeq || cfg.seq!=r.settingsSeq ||
     r.count<0 || r.count>5)return;
  // Running clocks and reminders keep counting through hibernation. The pet does not age.
  for(int i=0;i<6;i++){
    const bool on=r.running&(1<<i);
    clocks[i]->total=on && sleptMs>UINT32_MAX-r.totals[i]?UINT32_MAX:r.totals[i]+(on?sleptMs:0);
    clocks[i]->last=n;
    clocks[i]->running=on;
  }
  memcpy(assist.lap,r.laps,sizeof r.laps);
  memcpy(assist.lastAlarm,r.alarms,sizeof r.alarms);
  assist.lapCount=r.count;cycle=r.rounds;sessionSets=r.sets;breakLimit=r.limit;
  assist.waterAt=n-r.waterAge-sleptMs;assist.snoozeAt=n-r.snoozeAge-sleptMs;lastMinute=n-r.minuteAge;
  assist.pending=r.pending;assist.delayed=r.delayed;
  if(!memory.remove("resume1"))notice("Verifique memoria",SAD,n);
}
uint8_t *previous=nullptr;
void freeFrame(){free(previous);previous=nullptr;}
void sendRun(int start,int end){
  uint16_t row[128];
  const auto *pixels=g.getBuffer();
  for(int i=start;i<end;i++)row[i-start]=g.rgb(pixels[i]);
  lcd.drawRGBBitmap(start%128,start/128,row,end-start,1);
}
void fullFrame(){
  for(int start=0;start<128*128;start+=128)sendRun(start,start+128);
}
void present(){
  auto *pixels=g.getBuffer();
#if ARQ_TOUCH
  controls();
#if ARQ_LED
  rgb((finger.automatic && millis()-finger.last>=180000) || life.sleeping(hour)?0:faceColor);
#endif
  if(!previous && ESP.getFreeHeap()>84000
#if ARQ_WEB
     && !fetchBusy
#endif
  ){
    previous=(uint8_t*)malloc(128*128);
    largeFrame(g,pixels,nullptr);
    if(previous)memcpy(previous,pixels,128*128);
  }else largeFrame(g,pixels,previous);
#else
  if(!previous){
    fullFrame();
#if defined(ARDUINO_ARCH_ESP32)
    #if ARQ_WEB
    if(fetchBusy)return;
#endif
    if(ESP.getFreeHeap()<84000)return;
#endif
    constexpr size_t frameBytes=128*128;
    previous=(uint8_t*)malloc(frameBytes);
    if(previous)memcpy(previous,pixels,frameBytes);
    return;
  }
  for(int y=0;y<128;y++){
    int i=y*128,end=i+128;
    while(i<end){
      if(previous[i]==pixels[i]){i++;continue;}
      int first=i;
      do{previous[i]=pixels[i];i++;}while(i<end && previous[i]!=pixels[i]);
      sendRun(first,i);
    }
  }
#endif
}
bool blocked(Tick n){
#if ARQ_WEB
  if(fetchBusy || busyWeb(n))return true;
#endif
  return phone::pin>=0 || assist.pending || taskDue;
}
void powerMessage(const char *top,const char *bottom){
  g.fillScreen(0);textLine(top,40,cyan,2);textLine(bottom,78);
#if ARQ_TOUCH
  lcd.fillRect(240,0,80,240,0);largeFrame(g,g.getBuffer(),nullptr);
#else
  fullFrame();
#endif
}
// Seconds to sleep: the chosen nap, cut short 90 s before the next alarm or task warning.
// Zero when one is due within two minutes.
uint64_t napSeconds(){
  uint64_t s=naps[cursor]*60ULL;
  time_t t=time(nullptr);struct tm local;
  if(t<1700000000 || !localtime_r(&t,&local))return s;
  auto fit=[&](int64_t until){
    if(until<=0)return;
    if(until<=120){s=0;return;}
    if(uint64_t(until-90)<s)s=until-90;
  };
  int now=local.tm_hour*60+local.tm_min;
  for(int i=0;i<3;i++)if(cfg.active&(1<<i)){
    int m=(int(cfg.alarm[i])-now+1440)%1440;
    fit(int64_t(m?m:1440)*60-local.tm_sec);
  }
  for(int i=0;i<agenda.count;i++)fit(int64_t(agenda.items[i].due)-agenda.items[i].lead*60-t);
  return s;
}
#if defined(ARDUINO_ARCH_ESP32) && ARQ_TOUCH
// Everything this board can switch from software. The WS2812 and both LDOs stay powered.
void powerDown(bool touchWake){
  light(0);lcd.sendCommand(ILI9341_DISPOFF);lcd.sendCommand(ILI9341_SLPIN);delay(130);
  rgb(0);sound::sleep();
  digitalWrite(sound::amp,HIGH);gpio_hold_en(gpio_num_t(sound::amp));gpio_deep_sleep_hold_en();
  if(touchWake){
    // FT6336 polling mode keeps INT low while touched. Skip the wake source if the line is low.
    rtc_gpio_pullup_en(GPIO_NUM_17);rtc_gpio_pulldown_dis(GPIO_NUM_17);delay(5);
    if(digitalRead(17))esp_sleep_enable_ext0_wakeup(GPIO_NUM_17,0);
  }else touchSleep();
}
#endif
void finishPower(Tick n,time_t wakeAt=0){
  ending=false;
  if(blocked(n)){notice("Aguarde",DRY,n);return;}
#if defined(ARDUINO_ARCH_ESP32) && ARQ_TOUCH
  const bool manual=!wakeAt && page==HIBERNATE;
  uint64_t nap=manual?napSeconds():0;
  if(manual && !nap){notice("Alarme em breve",DRY,n);return;}
#endif
  freeFrame();powerMessage("Salvando","Mantenha ligado");
  if(!saveAll(n)){
#if ARQ_TOUCH
    controls(true);
#endif
    notice("ERRO! Nao desligue",SAD,millis(),9000);return;}
#if defined(ARDUINO_ARCH_ESP32)
  // Verifique o timer antes de desligar a rede e a tela.
  if(wakeAt){
    const time_t left=wakeAt-time(nullptr);
    if(left<10 || left>86400 || esp_sleep_enable_timer_wakeup(left*1000000ULL)!=ESP_OK){
      memory.remove("resume1");
      notice("Erro no horario",SAD,millis(),9000);
      return;
    }
  }
#endif
  parked=true;
#if ARQ_TOUCH
  rgb(0);digitalWrite(sound::amp,HIGH);
#elif ARQ_LED
  digitalWrite(11,LOW);
#endif
#if ARQ_WEB
  stopNet();
#endif
#if ARQ_BLE
  phone::stopRequested=true;
  for(int k=0;k<100 && phone::enabled;k++)delay(20);
#endif
#if defined(ARDUINO_ARCH_ESP32) && ARQ_TOUCH
  // Noite e bateria (wakeAt) usam o mesmo desligamento da hibernação manual: acordam pelo
  // timer ou pelo toque, e os contadores somam o tempo dormido.
  if(wakeAt || (manual && esp_sleep_enable_timer_wakeup(nap*1000000ULL)==ESP_OK)){
    powerMessage("Salvo","Hibernando");delay(800);
    powerDown(true);
    if(wakeAt){
      // Desconte a espera pelo Bluetooth e pelo LCD do tempo de sono.
      const time_t left=wakeAt-time(nullptr);
      if(left<=0 || left>86400){ESP.restart();return;}
      esp_sleep_enable_timer_wakeup(left*1000000ULL);
    }
    sleepKind=NAPPING;sleptFrom=wallUs();
    esp_deep_sleep_start();
  }
  if(page==POWER_OFF && esp_sleep_enable_timer_wakeup(offPoll*1000000ULL)==ESP_OK){
    powerMessage("Desligado","Ligue pelo USB");delay(1500);
    powerDown(false);
    sleepKind=SWITCHED_OFF;offChecks=0;offLast=batteryNow();
    esp_deep_sleep_start();
  }
#elif defined(ARDUINO_ARCH_ESP32)
  if(wakeAt || (page==HIBERNATE && esp_sleep_enable_timer_wakeup(naps[cursor]*60000000ULL)==ESP_OK)){
    powerMessage("Salvo","Hibernando");delay(800);
    lcd.enableDisplay(false);lcd.enableSleep(true);delay(130);
    if(wakeAt){
      // Desconte a espera pelo Bluetooth e pelo LCD do tempo de sono.
      const time_t left=wakeAt-time(nullptr);
      if(left<=0 || left>86400){ESP.restart();return;}
      esp_sleep_enable_timer_wakeup(left*1000000ULL);
    }
    esp_deep_sleep_start();
  }
#endif
  powerMessage("SALVO","Pode desligar");
}
void checkNight(Tick n){
#if defined(ARDUINO_ARCH_ESP32)
  static Tick checked=0;
  static time_t retryAfter=0;
#if ARQ_TOUCH
  static Tick lastTouch=0;
  if(finger.down)lastTouch=n;
#endif
  if(n-checked<1000)return;
  checked=n;
  const time_t now=time(nullptr);
  const int seconds=nightSeconds(now);
  if(seconds<60 || now<retryAfter || radioOnly || clearing || blocked(n) ||
     assist.delayed || agendaError || (page==GAMES && game.phase==Arcade::PLAY) || n-lastInput<60000)return;
#if ARQ_TOUCH
  if(n-lastTouch<60000)return;
#else
  if(keys.a.raw || keys.b.raw || keys.a.down || keys.b.down)return;
#endif
#if ARQ_WEB
  if(lastHttp && n-lastHttp<60000)return;
#endif
  for(auto *w:clocks)if(w->running)return;
  if(agenda.count && agenda.items[0].due<=now+seconds)return;
  if(alarmDuringNight(now,seconds,cfg.active,cfg.alarm))return;
  retryAfter=now+300; // Limita tentativas caso a gravação falhe.
  finishPower(n,now+seconds);
#endif
}
void conserve(Tick n){
#if ARQ_BLE
  phone::eco=extra.portable;
  if(phone::enabled && previous && ESP.getFreeHeap()<36000)freeFrame();
#endif
#if defined(ARDUINO_ARCH_ESP32) && ARQ_TOUCH
  // 80 MHz keeps Wi-Fi, BLE, SPI at 40 MHz and I2S running; only the CPU slows down.
  static const uint32_t normal=getCpuFrequencyMhz();
  bool calm=!finger.down && !blocked(n) && (!phone::linked() || phone::secure) &&
    (!finger.light || (extra.portable && page==FACE && n-finger.last>=15000));
  uint32_t wanted=calm && normal>80?80:normal;
  if(getCpuFrequencyMhz()!=wanted)setCpuFrequencyMhz(wanted);
#endif
#if defined(ARDUINO_ARCH_ESP32) && !ARQ_TOUCH
  static const uint32_t normal=getCpuFrequencyMhz();
  bool idle=extra.portable && page==FACE && n-lastInput>=15000 &&
    !keys.a.raw && !keys.b.raw && !keys.a.down && !keys.b.down && !blocked(n) &&
    (!phone::linked() || phone::secure);
  uint32_t wanted=idle && normal>80 ? 80 : normal;
  if(getCpuFrequencyMhz()!=wanted)setCpuFrequencyMhz(wanted);
  if(!idle || WiFi.getMode()!=WIFI_OFF || n-noticed<duration)return;
#if ARQ_BLE
  if(phone::enabled || NimBLEDevice::isInitialized())return;
#endif
  for(auto *w:clocks)if(w->running)return;
  Tick elapsed=millis()-lastFrame,period=life.sleeping(hour)?200:100;
  if(elapsed>=period-10)return;
  Tick ms=period-elapsed;if(ms>45)ms=45;
  if(gpio_wakeup_enable(gpio_num_t(KEY_A),GPIO_INTR_LOW_LEVEL)==ESP_OK &&
     gpio_wakeup_enable(gpio_num_t(KEY_B),GPIO_INTR_LOW_LEVEL)==ESP_OK &&
     esp_sleep_enable_gpio_wakeup()==ESP_OK &&
     esp_sleep_enable_timer_wakeup(ms*1000ULL)==ESP_OK)esp_light_sleep_start();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
  gpio_wakeup_disable(gpio_num_t(KEY_A));gpio_wakeup_disable(gpio_num_t(KEY_B));
#endif
}
// Dark screen wait. In Portable mode with both radios off, light sleep until the timer
// or the touch INT line (GPIO 17, low while a finger is down).
void doze(Tick n,Tick ms){
#if defined(ARDUINO_ARCH_ESP32) && ARQ_TOUCH
  bool radios=WiFi.getMode()!=WIFI_OFF;
#if ARQ_BLE
  radios=radios || phone::enabled || NimBLEDevice::isInitialized();
#endif
  if(extra.portable && !radios && !sound::busy && !blocked(n) && digitalRead(17) &&
     gpio_wakeup_enable(GPIO_NUM_17,GPIO_INTR_LOW_LEVEL)==ESP_OK &&
     esp_sleep_enable_gpio_wakeup()==ESP_OK &&
     esp_sleep_enable_timer_wakeup(ms*1000ULL)==ESP_OK){
    esp_light_sleep_start();
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
    gpio_wakeup_disable(GPIO_NUM_17);
    return;
  }
#endif
  delay(ms);
}
