#include <cassert>
#include <atomic>
#include <string>
#include <cstdint>
using Tick=uint32_t;
Tick now=0;
Tick millis(){return now;}
enum {WL_CONNECTED=3,PORTAL=4,WIFI_OFF=0};
struct ESPMock{void restart(){}} ESP;
struct W{int modeVal=1;int status(){return modeVal?3:0;}void mode(int m){modeVal=m;}void softAPdisconnect(bool){}}WiFi;
struct WebServer{WebServer(int){}void begin(){}void stop(){}void handleClient(){}};
struct Mode{int portable=1;}extra;
bool wifi=true;int page=0;
using String=std::string;
void networkBegin();
// PORTAL_GLOBALS
void networkBegin(){netNap=ntpDone=false;onlineMode=true;WiFi.mode(1);}
void netRetry(Tick){} // troca de rede: testada em tests/net_pick.cpp
// PORTAL_TICK
void step(Tick n){now=n;networkTick(n);}
#include <cstdio>
int main(){
 step(500000);assert(onlineMode);
 timeReceived(nullptr);step(501000);step(560999);assert(onlineMode);
 page=PORTAL;step(561001);assert(onlineMode);
 page=0;uploading=true;step(562000);assert(onlineMode);
 uploading=false;lastHttp=562000;step(681999);assert(onlineMode);
 step(682000);assert(netNap&&!onlineMode&&!webRunning);
 step(682000+21600000-1);assert(!onlineMode);
 step(682000+21600000);assert(onlineMode&&!netNap);
 extra.portable=0;timeReceived(nullptr);step(23000000);step(24000000);assert(onlineMode);
 extra.portable=1;step(24001000);assert(!onlineMode);extra.portable=0;step(24002000);assert(onlineMode);
 puts("OK: NTP, panel, OTA, WiFi sleep and wake");
}
