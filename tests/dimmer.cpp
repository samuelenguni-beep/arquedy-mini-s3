// Curvas do brilho da tela (ArquedyMini/Dimmer.h): apagar em 5 s + 3 s e acender em 10 s.
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include "../ArquedyMini/Dimmer.h"
using namespace dimmer;
int main(){
  const unsigned off=30000; // menor prazo do menu
  for(int full:{26,128,255}){
    const int low=dimmer::low(full);
    assert(low>=full/5&&low<=(full*3+9)/10); // 20% a 30%
    // Cheio até 8 s antes do prazo.
    assert(idle(full,0,off)==full&&idle(full,off-8001,off)==full&&idle(full,off-8000,off)==full);
    // 5 s descendo até ~25%, sem subir em nenhum momento; depois 3 s até 0.
    int prev=full;
    for(unsigned ms=off-8000;ms<=off+1000;ms+=10){
      int v=idle(full,ms,off);assert(v<=prev&&v>=0);prev=v;
    }
    assert(idle(full,off-3000,off)==low);
    assert(idle(full,off-1,off)>=0&&idle(full,off,off)==0&&idle(full,off+60000,off)==0);
    // Prazo de 5 min: a descida também começa 8 s antes.
    assert(idle(full,300000-8001,300000)==full&&idle(full,300000-3000,300000)==low&&!idle(full,300000,300000));
    // Despertar: 1 no primeiro instante, metade em 5 s, cheio em 10 s, sem passar do brilho.
    assert(rise(0,full,0)==1);
    assert(rise(0,full,5000)==full/2);
    assert(rise(0,full,9999)<full&&rise(0,full,10000)==full&&rise(0,full,60000)==full);
    prev=0;
    for(unsigned ms=0;ms<=10000;ms+=10){int v=rise(0,full,ms);assert(v>=prev&&v<=full);prev=v;}
    // De um patamar aceso chega antes, no mesmo ritmo.
    assert(rise(low,full,0)==low&&rise(low,full,7500)==full);
  }
  // Prazo curto demais para as duas etapas: a descida começa já.
  assert(idle(255,0,4000)==255&&idle(255,8000,4000)==0);
  puts("brilho gradual OK");
}
