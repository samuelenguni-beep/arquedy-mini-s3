#pragma once
#include <stdint.h>
namespace radio {
enum Profile : uint8_t { OFF=0, MEDIA=1, KEYS=2, ALERTS=3 };
inline Profile saved(int key,int bonds){
  if(bonds<=0)return OFF;
  return key>=MEDIA && key<=ALERTS ? Profile(key) : MEDIA;
}
// Service Solicitation, UUID in Bluetooth little endian byte order.
constexpr uint8_t ams[]={17,0x15,0xdc,0xf8,0x55,0xad,0x02,0xc5,0xf4,0x8e,
  0x3a,0x43,0x36,0x0f,0x2b,0x50,0xd3,0x89};
constexpr uint8_t ancs[]={17,0x15,0xd0,0x00,0x2d,0x12,0x1e,0x4b,0x0f,0xa4,
  0x99,0x4e,0xce,0xb5,0x31,0xf4,0x05,0x79};
constexpr const char* name(Profile p){
  return p==KEYS?"Arq Som":p==ALERTS?"Arq Avisos":"Arquedy9";
}
inline bool wifiDue(uint32_t elapsed,bool connected,bool secured,uint32_t linkAge){
  if(connected && !secured)return false;
  return connected ? linkAge>=6000 : elapsed>=8000;
}
inline bool protect(uint32_t now,uint32_t started,bool enabled,bool linked,bool secure,uint32_t linkAt){
  if(!enabled)return false;
  return linked ? (!secure || now-linkAt<9000u) : now-started<30000u;
}
inline bool canSleep(uint32_t now,uint32_t idle,bool portable,bool linked,bool menu){
  return portable && !linked && !menu && now-idle>=180000u;
}
}
