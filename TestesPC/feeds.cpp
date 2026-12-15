#include "Bulletin.h"
#include "Life.h"
#include <cassert>
#include <cstdio>
using namespace feeds;
using namespace arq;

void input(Reader& r,const char* s){while(*s)r.push(*s++);}
int main(){
  Reader weather(WEATHER);
  input(weather,R"({"current":{"temperature_2m":26.2,"weather_code":2},"hourly":{"time":["2026-03-01T22:00","2026-03-01T23:00","2026-03-02T00:00","2026-03-02T01:00","2026-03-02T02:00","2026-03-02T03:00"],"precipitation_probability":[5,60,40,0,1,20],"precipitation":[0,0,0,0,0,0],"temperature_2m":[26,25,25,24,23,22]}})");
  assert(weather.finish() && weather.out.rain && weather.out.count==4);
  weather.forecast.chance[1]=59;weather.forecast.finish(weather.out);assert(!weather.out.rain);
  weather.forecast.mm[1]=0.2f;weather.forecast.finish(weather.out);assert(weather.out.rain);
  Reader bad(WEATHER);input(bad,"{\"current\":");assert(!bad.finish());
  Reader news(NEWS);input(news,"<rss><item><title><![CDATA[A &amp; B]]></title><atom:subtitle>Breve resumo</atom:subtitle></item></rss>");
  assert(news.finish() && !strcmp(news.out.list[0].title,"A & B") && !strcmp(news.out.list[0].detail,"Breve resumo"));
  Reader game(RESULTS);
  input(game,R"({"events":[{"date":"2026-01-01T01:00Z","competitions":[{"competitors":[{"id":"2026","homeAway":"home","team":{"abbreviation":"SAO"},"score":{"displayValue":"2"}},{"id":"888","homeAway":"away","team":{"abbreviation":"ABC"},"score":{"displayValue":"1"}}],"status":{"type":{"state":"post","completed":true}}}]}]})");
  assert(game.finish() && !strcmp(game.out.list[0].title,"SAO 2-1 ABC"));
  assert(strstr(game.out.list[0].detail,"31/12/2025"));
  Reader future(NEXT);
  input(future,R"({"events":[{"date":"2027-01-10T20:00Z","timeValid":false,"competitions":[{"competitors":[{"id":"2026","homeAway":"away","team":{"abbreviation":"SAO"}},{"id":"888","homeAway":"home","team":{"abbreviation":"XYZ"}}],"status":{"type":{"state":"pre"}}}]}]})");
  assert(future.finish() && !strcmp(future.out.list[0].title,"XYZ x SAO") && strstr(future.out.list[0].detail,"A definir"));
  Life life;Pet pet;life.phase=SWEET;life.phaseUntil=175;
  uint32_t seed=203;
  for(int i=0;i<10000;i++){
    seed=1664525u*seed+1013904223u;
    auto previous=life.phase;
    life.minute(pet,false,false,seed,i%101);
    unsigned dt=life.phaseUntil-pet.minutes;
    assert(previous!=life.phase);
    if(life.phase==DRY)assert(dt>=10 && dt<=30);
    if(life.phase==FUN)assert(dt>=5 && dt<=15);
    if(life.phase==SWEET)assert(dt>=2 && dt<=8);
    pet.minutes=life.phaseUntil;
  }
  life.patience=80;life.boredom=60;assert(life.mood(pet,12,false,false)==BORED);
  life.boredom=90;assert(life.mood(pet,12,false,false)==SAD);
  Temper temper;temper.provoke(0xfffffff0,2);assert(temper.angry(1000));assert(!temper.angry(180000));
  Acting a;
  for(int i=1;i<=500;i++){a.run(DRY,i*21000u,seed+=997343);assert(a.interval>=5000 && a.interval<=20000);}
  puts("OK: weather/rain, news, fixture, result, UTC-3, 10000 phases, mood, rollover and animations");
}
