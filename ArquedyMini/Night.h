#pragma once
// Horários em minutos locais. Cada entrada corresponde à manhã do despertar.
// -1 desativa a noite. Domingo, segunda, terça, quarta, quinta, sexta, sábado.
struct NightWindow { int start, wake; };
constexpr NightWindow nights[]={
  {23*60,5*60}, {23*60,5*60}, {23*60,5*60}, {23*60,5*60},
  {23*60,5*60}, {23*60,5*60}, {23*60,5*60}
};

// Use o deslocamento fixo do projeto mesmo antes de configTime após deep sleep.
inline int nightSeconds(time_t now){
  if(now<=1700000000)return 0;
  const time_t local=now+UTC_OFFSET;
  const int day=(local/86400+4)%7, sec=local%86400;
  const auto today=nights[day], tomorrow=nights[(day+1)%7];
  if(today.start>=0 && sec<today.wake*60)return today.wake*60-sec;
  if(tomorrow.start>0 && sec>=tomorrow.start*60)
    return 86400-sec+tomorrow.wake*60;
  return 0;
}

inline bool alarmDuringNight(time_t now,int seconds,unsigned active,const uint16_t *alarms){
  const int sec=(now+UTC_OFFSET)%86400;
  for(int i=0;i<3;i++){
    if(!(active&(1u<<i)))continue;
    const int at=alarms[i]*60;
    if(sec/60==alarms[i] || (at-sec+86400)%86400<=seconds)return true;
  }
  return false;
}
