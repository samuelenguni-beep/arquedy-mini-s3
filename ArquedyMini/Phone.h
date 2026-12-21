#pragma once
#include "Config.h"
#include "Core.h"
#include "RadioPolicy.h"
#if ARQ_BLE
#include <NimBLEDevice.h>
#include "NimBLECompat.h"
#include <NimBLEHIDDevice.h>
#include <atomic>
namespace phone {
using arq::Track;
static std::atomic<bool> eco{false}, stopRequested{false};
static std::atomic<int> handle{-1}, pin{-1};
static std::atomic<bool> secure{false}, ready{false}, enabled{false};
static std::atomic<unsigned> epoch{0}, connectedAt{0},askedAt{0};
static std::atomic<int> reason{0};
static std::atomic<bool> requested{false},confirming{false},forgetting{false};
static NimBLEServer *server;
static std::atomic<int> stage{0},lastStage{0},securityCode{0},attempts{0};
static bool hid=false;
static radio::Profile profile=radio::OFF;
static std::atomic<bool> inMenu{false},advertising{false},monitor{false},reselect{false};
static std::atomic<int> gapCount{0},gapError{0},encStatus{-1},advError{0},advRestarts{0};
static std::atomic<uint32_t> radioAt{0};
static std::atomic<bool> ancsReady{false};
static int onGap(ble_gap_event *ev,void*){
  // Listener only: NimBLE remains responsible for handling the event.
  if(ev->type==BLE_GAP_EVENT_CONNECT){
    gapCount++;
    if(ev->connect.status)gapError=ev->connect.status;
    else encStatus=-1;
  }else if(ev->type==BLE_GAP_EVENT_ENC_CHANGE)encStatus=ev->enc_change.status;
  else if(ev->type==BLE_GAP_EVENT_ADV_COMPLETE)advError=ev->adv_complete.reason;
  return 0;
}
inline bool protecting(uint32_t now){
  return radio::protect(now,radioAt,enabled,handle>=0,secure,connectedAt);
}
inline bool prepare(){
  if(NimBLEDevice::isInitialized() && monitor)return true;
  if(!NimBLEDevice::isInitialized() && !NimBLEDevice::init("Arquedy9"))return false;
  monitor=NimBLEDevice::setCustomGapHandler(onGap);
  return true;
}
inline bool announce(){
  auto *ad=NimBLEDevice::getAdvertising();
  if(handle>=0 || stopRequested || reselect)return false;
  if(!ad->isAdvertising()){
    if(!ad->start()){advertising=false;stage=12;return false;}
    advRestarts++;
  }
  advertising=ad->isAdvertising();
  if(handle<0 && advertising && (stage==0 || stage==11 || stage==12))stage=1;
  return advertising;
}
static NimBLECharacteristic *media=nullptr;
static std::atomic<bool> subscribed{false};

inline const char *name(){return radio::name(profile);}
inline const char *progress(){
  static const char *labels[]={"Desligado","Anunciando","Link BLE","Seguranca","Codigo","Confirmando","Pareado","Buscando AMS","Musica pronta","Aguardando HID","Controle pronto","Desconectado","Erro ao iniciar"};
  return labels[stage.load()];
}
struct Sub: NimBLECharacteristicCallbacks{
  void onSubscribe(NimBLECharacteristic*,NimBLEConnInfo&,uint16_t v)override{subscribed=(v&1)!=0;}
};
static Sub sub;
static QueueHandle_t commands;
static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static Track data;
static std::atomic<int> alert{-1},signalDb{-127};
static std::atomic<bool> wantsNotices{false};
inline int takeAlert(){return alert.exchange(-1);}
static void news(NimBLERemoteCharacteristic*,uint8_t *p,size_t n,bool){
  if(wantsNotices && n>=8 && p[0]==0 && !(p[1]&4))alert=p[2];
}
static bool appleServices(NimBLEClient *c,bool readTime){
  if(readTime && time(nullptr)<1700000000){
    auto *clockSvc=c->getService(NimBLEUUID(uint16_t(0x1805)));
    if(clockSvc){
      auto *ch=clockSvc->getCharacteristic(NimBLEUUID(uint16_t(0x2a2b)));
      if(ch){
        auto bytes=ch->readValue();
        if(bytes.size()>=7){
          const uint8_t *p=bytes.data();
          struct tm tmv={};tmv.tm_year=(p[0]|(p[1]<<8))-1900;tmv.tm_mon=p[2]-1;
          tmv.tm_mday=p[3];tmv.tm_hour=p[4];tmv.tm_min=p[5];tmv.tm_sec=p[6];
          if(tmv.tm_year>=124 && tmv.tm_year<190 && tmv.tm_mon>=0 && tmv.tm_mon<12){
            timeval t={mktime(&tmv),0};settimeofday(&t,nullptr);
          }
        }
      }
    }
  }
  if(!wantsNotices)return false;
  auto *svc=c->getService(NimBLEUUID("7905F431-B5CE-4E99-A40F-4B1E122D00D0"));
  if(!svc)return false;
  auto *ch=svc->getCharacteristic(NimBLEUUID("9FBF120D-6301-42D9-8C58-25E699A21DBD"));
  return ch && ch->subscribe(true,news);
}
inline Track snapshot(){
  portENTER_CRITICAL(&mux); Track copy=data; portEXIT_CRITICAL(&mux);
  return copy;
}
static void update(NimBLERemoteCharacteristic*,uint8_t *p,size_t n,bool){
  portENTER_CRITICAL(&mux);
  data.parse(p,n,millis());
  portEXIT_CRITICAL(&mux);
}
struct Callbacks: NimBLEServerCallbacks {
  void onConnect(NimBLEServer*,NimBLEConnInfo &info) override {
    if(handle>=0 || stopRequested || reselect){server->disconnect(info.getConnHandle());return;}
    advertising=false;stage=2;attempts++;securityCode=0;requested=false;connectedAt=millis();
    bool immediate=profile==radio::ALERTS;
    requested=immediate;
    handle=info.getConnHandle();
    if(immediate){
      // ESP-IDF ANCS sequence: request security as soon as the link is up.
      requested=true;stage=3;
      int rc=0;
      if(!NimBLEDevice::startSecurity(info.getConnHandle(),&rc))reason=-3;
      securityCode=rc;
    }
  }
  void onConfirmPassKey(NimBLEConnInfo& info,uint32_t number) override {
    if(handle!=info.getConnHandle())return;
    stage=4;askedAt=millis();confirming=true;pin=int(number);
  }
  uint32_t onPassKeyDisplay() override {
    int value=100000+esp_random()%900000;
    stage=4;askedAt=millis();confirming=false;pin=value;return value;
  }
  void onAuthenticationComplete(NimBLEConnInfo &info) override {
    if(handle!=info.getConnHandle())return;
    pin=-1;confirming=false;secure=info.isEncrypted() && info.isAuthenticated();
    if(secure)stage=6;else server->disconnect(info.getConnHandle());
  }
  void onDisconnect(NimBLEServer*,NimBLEConnInfo& info,int why) override {
    if(handle!=info.getConnHandle())return;
    ancsReady=false;radioAt=millis();
    lastStage=stage.load();stage=11;reason=why;subscribed=false;confirming=false;
    secure=false;ready=false;handle=-1;pin=-1;epoch++;
    portENTER_CRITICAL(&mux); data=Track{};portEXIT_CRITICAL(&mux);
    xQueueReset(commands);
  }
};
static Callbacks cb;
inline bool compare(){return confirming.load();}
inline void answer(bool yes){
  int h=handle;
  if(h<0 || !confirming.exchange(false))return;
  pin=-1;stage=5;
  auto info=server->getPeerInfoByHandle(h);
  if(info.getConnHandle()==h)NimBLEDevice::injectConfirmPasskey(info,yes);
}
inline void forget(){
  if(enabled)forgetting=true;
}
inline int statusCode(){return reason;}
inline bool linked(){return handle>=0;}
// Todas as operações GATT bloqueantes ficam fora da tarefa de desenho.
static void worker(void*) {
  NimBLERemoteCharacteristic *remote=nullptr;
  unsigned session=epoch.load();
  uint32_t idleSince=millis();
  int power=9;
  uint32_t retry=0,lastCheck=0,lastApple=0,rssiAt=0;bool notifications=false;
  for(;;){
    vTaskDelay(pdMS_TO_TICKS(60));
    if(handle>=0 || !eco || forgetting || inMenu)idleSince=millis();
    if((stopRequested || reselect) && handle>=0){
      server->disconnect(handle.load());continue;
    }
    if(session!=epoch.load()){
      idleSince=millis();
      if(power!=9 && NimBLEDevice::setPower(9))power=9;
      server->deleteClient(); remote=nullptr; ready=false;
      session=epoch.load();retry=lastApple=0;notifications=false;signalDb=-127;alert=-1;
      if(!forgetting && !stopRequested && !reselect)announce();
    }
    if(forgetting){
      if(handle>=0){server->disconnect(handle.load());continue;}
      NimBLEDevice::getAdvertising()->stop();
      reason=NimBLEDevice::deleteAllBonds()?0:-2;
      forgetting=false;radioAt=millis();announce();continue;
    }
    if(handle<0){
      // Only the BLE worker releases GATT resources. Keep bonds in NVS.
      if(stopRequested || reselect || radio::canSleep(millis(),idleSince,eco,handle>=0,inMenu)){
        auto *ad=NimBLEDevice::getAdvertising();
        ad->stop();
        vTaskDelay(pdMS_TO_TICKS(100));
        if(handle>=0 || server->getConnectedCount() || ad->isAdvertising() || forgetting ||
           session!=epoch.load() || (!stopRequested && !reselect && (!eco || inMenu)))continue;
        if(NimBLEDevice::deinit(true)){
          server=nullptr;media=nullptr;stage=0;pin=-1;ready=false;subscribed=false;
          signalDb=-127;stopRequested=false;reselect=false;advertising=false;enabled=false;
          vTaskDelete(nullptr);return;
        }
        idleSince=millis();stage=12;
      }
      if(millis()-lastCheck>=750){
        lastCheck=millis();
        if(handle<0)announce();
      }
      continue;
    }
    if(!secure){
      uint32_t now=millis();
      if(pin<0 && now-connectedAt>=180 && !requested.exchange(true)){
        stage=3;
        int rc=0;
        if(!NimBLEDevice::startSecurity(handle.load(),&rc))reason=-3;
        securityCode=rc;
      }
      if(pin>=0 && now-askedAt>25000){answer(false);server->disconnect(handle.load());}
      else if(pin<0 && now-connectedAt>30000)server->disconnect(handle.load());
      continue;
    }
    if(millis()-rssiAt>=3000){
      rssiAt=millis();int8_t rssi;
      if(!ble_gap_conn_rssi(handle.load(),&rssi))signalDb=rssi;
    }
    int db=signalDb.load();
    int target=!eco || db<-75 ? 9 : db>=-63 ? 0 : power;
    if(target!=power && NimBLEDevice::setPower(target))power=target;
    if(hid){
      ready=subscribed.load() && secure.load();
      stage=ready?10:9;
      uint8_t cmd;
      if(ready && xQueueReceive(commands,&cmd,0)==pdTRUE){
        int h=handle;
        uint8_t key=cmd==2?1:cmd==3?2:cmd==4?4:cmd==5?8:16,up=0;
        if(h>=0 && media->notify(&key,1,uint16_t(h))){
          vTaskDelay(pdMS_TO_TICKS(45));
          if(session==epoch.load() && h==handle)media->notify(&up,1,uint16_t(h));
        }
      }
      continue;
    }
    if(millis()-connectedAt<1500)continue;
    if(!lastApple || (wantsNotices && !notifications && millis()-lastApple>30000)){
      auto *client=server->getClient(uint16_t(handle.load()));
      if(client){
        bool subscribedNow=appleServices(client,!lastApple);lastApple=millis();
        if(session==epoch.load() && secure){notifications=subscribedNow;ancsReady=subscribedNow;}
      }
      if(session!=epoch.load())continue;
    }
    if(!ready){
      if(retry && millis()-retry<8000)continue;
      retry=millis();stage=7;
      auto *client=server->getClient(uint16_t(handle.load()));
      if(!client)continue;
      auto *svc=client->getService(NimBLEUUID("89D3502B-0F36-433A-8EF4-C502AD55F8DC"));
      if(!svc)continue;
      auto *events=svc->getCharacteristic(NimBLEUUID("2F7CABCE-808D-411F-9A0C-BB92BA96C102"));
      remote=svc->getCharacteristic(NimBLEUUID("9B3C81D8-57B1-4A8A-B8DF-0E56F7CA51C2"));
      uint8_t track[]={2,0,2,3}, player[]={0,1};
      if(events && events->subscribe(true,update) &&
         events->writeValue(track,sizeof track,true) &&
         events->writeValue(player,sizeof player,true) && session==epoch.load() && secure){ready=true;stage=8;}
    }
    uint8_t op;
    if(ready && remote && session==epoch.load() && xQueueReceive(commands,&op,0)==pdTRUE)
      remote->writeValue(&op,1,true);
  }
}
inline void begin(radio::Profile mode=radio::MEDIA){
  if(enabled || server)return;
  stopRequested=false;reselect=false;profile=mode;hid=mode==radio::KEYS;
  gapCount=0;gapError=0;encStatus=-1;advError=0;advRestarts=0;attempts=0;
  lastStage=0;reason=0;securityCode=0;advertising=false;ancsReady=false;
  if(!commands)commands=xQueueCreate(4,sizeof(uint8_t));
  if(!commands || !prepare() || !NimBLEDevice::setDeviceName(name())){stage=12;return;}
  NimBLEDevice::setMTU(247);
  NimBLEDevice::setSecurityAuth(true,true,true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_YESNO);
  NimBLEDevice::setSecurityInitKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
  NimBLEDevice::setSecurityRespKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
  server=NimBLEDevice::createServer();
  if(!server){stage=12;NimBLEDevice::deinit(true);return;}
  bindServer(*server,cb);
  server->advertiseOnDisconnect(false);
  NimBLEAdvertisementData adv,scan;
  bool ok=adv.setFlags(6) && scan.setName(name());
  if(hid){
    // Apenas controle de consumidor: play/pause, avancar e voltar.
    NimBLEHIDDevice device(server);
    uint8_t report[]={0x05,0x0c,0x09,0x01,0xa1,0x01,0x85,0x01,
      0x15,0,0x25,1,0x75,1,0x95,5,0x09,0xcd,0x09,0xb5,0x09,0xb6,0x09,0xe9,0x09,0xea,
      0x81,2,0x95,3,0x81,3,0xc0};
    device.setManufacturer("Arquedy");
    device.setHidInfo(0,2);
    device.setReportMap(report,sizeof report);
    media=device.getInputReport(1);
    if(!media){stage=12;if(NimBLEDevice::deinit(true))server=nullptr;return;}
    bindMedia(*media,sub);media->setValue(uint8_t(0));
    ok=ok && adv.setAppearance(0x03c0) && adv.addServiceUUID(NimBLEUUID(uint16_t(0x1812)));
  }else{
    // 25 bytes in the primary packet. The active scan carries the name.
    bool alerts=mode==radio::ALERTS;
    ok=ok && adv.setAppearance(0x00c0) &&
       adv.addData(alerts?radio::ancs:radio::ams,sizeof radio::ams);
    if(alerts)ok=ok && scan.addData(radio::ams,sizeof radio::ams);
  }
  server->start();
  NimBLEDevice::setPower(9);
  auto *ad=NimBLEDevice::getAdvertising();
  ad->setConnectableMode(BLE_GAP_CONN_MODE_UND);
  ad->enableScanResponse(true);
  ad->setMinInterval(32);ad->setMaxInterval(32);
  if(!ok || !ad->setAdvertisementData(adv) || !ad->setScanResponseData(scan) ||
    xTaskCreate(worker,"arq_ble",7168,nullptr,2,nullptr)!=pdPASS){
    stage=12;if(NimBLEDevice::deinit(true)){server=nullptr;media=nullptr;}return;
  }
  radioAt=millis();enabled=true;announce();
}
inline bool send(uint8_t op){return ready && xQueueSend(commands,&op,0)==pdTRUE;}
}
#else
namespace phone {
constexpr bool secure=false,ready=false,enabled=false;
constexpr int pin=-1;
inline arq::Track snapshot(){return {};}
inline void begin(radio::Profile=radio::MEDIA){}
inline bool protecting(uint32_t){return false;}
constexpr bool hid=false;
static bool wantsNotices=false;
static int signalDb=-127;
inline int takeAlert(){return -1;}
constexpr int lastStage=0,securityCode=0,attempts=0,stage=0;
inline const char *name(){return "BLE desligado";}
inline const char *progress(){return "Sem BLE";}
inline bool compare(){return false;}
inline void answer(bool){}
inline void forget(){}
inline int statusCode(){return 0;}
inline bool linked(){return false;}
inline bool send(uint8_t){return false;}
}
#endif

