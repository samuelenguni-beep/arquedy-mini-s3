#pragma once
#include <stdint.h>
namespace ft6336 {
enum Result { ERROR, UP, DOWN, CANCEL };
// Registers 0x02..0x06: TD_STATUS, P1_XH, P1_XL, P1_YH, P1_YL.
inline Result decode(const uint8_t *p,int &x,int &y){
  int count=p[0]&15;
  if(count==0)return UP;
  if(count!=1)return CANCEL;
  int px=((p[1]&15)<<8)|p[2],py=((p[3]&15)<<8)|p[4];
  if(px>240 || py>320)return CANCEL;
  x=py<320?py:319;
  y=px<240?239-px:0;
  return DOWN;
}
}
