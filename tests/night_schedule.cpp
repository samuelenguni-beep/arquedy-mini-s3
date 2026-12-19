#include <cassert>
#include <ctime>
#include <cstdint>
constexpr int UTC_OFFSET=-10800;
#include "../ArquedyMini/Night.h"
int main(){
  // Domingo 04/01/2026, 00:00 em Brasília.
  const time_t sunday=1767495600;
  assert(nightSeconds(0)==0);
  for(int i=0;i<7*86400;i++){
    int day=i/86400,sec=i%86400;
    int expected=0;
    if(day>=1 && day<=5 && sec<18000)expected=18000-sec;
    if(day<=4 && sec>=82800)expected=104400-sec;
    assert(nightSeconds(sunday+i)==expected);
  }
  uint16_t alarms[]={23*60+1,120,300};
  const auto n=sunday+23*3600;
  assert(!alarmDuringNight(n,21600,0,alarms));
  for(int bit=1;bit<=4;bit*=2)assert(alarmDuringNight(n,21600,bit,alarms));
  assert(!alarmDuringNight(n+7200,14400,1,alarms));
  assert(alarmDuringNight(n+10850,10750,2,alarms));
  alarms[2]=301;
  assert(!alarmDuringNight(n,21600,4,alarms));
}
