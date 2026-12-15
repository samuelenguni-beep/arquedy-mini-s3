#include "RadioPolicy.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cassert>
enum {BLE_GAP_EVENT_CONNECT=1,BLE_GAP_EVENT_ENC_CHANGE,BLE_GAP_EVENT_ADV_COMPLETE};
struct ble_gap_event{
 int type;
 struct {int status;} connect,enc_change;
 struct {int reason;} adv_complete;
};
struct FakeAdv{
 bool active=false,works=true;
 bool isAdvertising(){return active;}
 bool start(){active=works;return active;}
};
FakeAdv ad;
struct NimBLEDevice{static FakeAdv* getAdvertising(){return &ad;}};
std::atomic<int> handle{-1},stage{0};
std::atomic<bool> stopRequested{false};
// PHONE_EVENTS
// PHONE_ADVERTISE
int main(){
  using namespace radio;
  assert(saved(1,0)==OFF && saved(2,1)==KEYS && saved(0,1)==MEDIA);
  assert(saved(3,2)==ALERTS && saved(255,0)==OFF);
  assert(!wifiDue(7999,false,false,0) && wifiDue(8000,false,false,0));
  assert(!wifiDue(31000,true,false,23000));
  assert(!wifiDue(31000,true,true,5999) && wifiDue(31000,true,true,6000));
  assert(protect(20,UINT32_MAX-19,true,false,false,0));
  assert(!protect(31000,0,true,false,false,0));
  assert(protect(31000,0,true,true,false,0));
  assert(protect(31000,0,true,true,true,30000));
  assert(!protect(39000,0,true,true,true,30000));
  assert(!canSleep(180001,0,true,false,true));
  assert(!canSleep(180001,0,true,true,false));
  assert(canSleep(180000,0,true,false,false));
  assert(!canSleep(180000,0,false,false,false));
  assert(sizeof(ancs)==18 && sizeof(ams)==18 && ancs[1]==0x15 && ams[1]==0x15);
  assert(3+4+sizeof(ancs)<=31 && strlen(name(ALERTS))+2+sizeof(ams)<=31);
  assert(announce() && stage==1 && advertising && advRestarts==1);
  assert(announce() && advRestarts==1);
  ble_gap_event ev={};ev.type=BLE_GAP_EVENT_CONNECT;
  ev.connect.status=62;onGap(&ev,nullptr);
  assert(gapError==62 && gapCount==1 && handle<0);
  ev.connect.status=0;onGap(&ev,nullptr);
  assert(gapError==62 && gapCount==2 && encStatus==-1);
  ev.type=BLE_GAP_EVENT_ENC_CHANGE;ev.enc_change.status=5;onGap(&ev,nullptr);assert(encStatus==5);
  ev.enc_change.status=0;onGap(&ev,nullptr);assert(encStatus==0);
  ev.type=BLE_GAP_EVENT_ADV_COMPLETE;ev.adv_complete.reason=11;onGap(&ev,nullptr);assert(advError==11);
  stage=11;ad.active=false;assert(announce() && stage==1 && advRestarts==2);
  handle=3;assert(!announce());handle=-1;
  stopRequested=true;assert(!announce());stopRequested=false;
  reselect=true;assert(!announce());reselect=false;
  ad.active=false;ad.works=false;assert(!announce() && stage==12 && !advertising);
  ad.works=true;assert(announce() && stage==1);
  puts("OK: GAP error/success, encryption, advertising restart, profiles, grace periods, portable mode and rollover");
}
