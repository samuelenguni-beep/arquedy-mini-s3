#pragma once
// Curvas do brilho da tela, em valores de PWM (0..255). Sem dependências: testado em tests/dimmer.cpp.
// full é o brilho escolhido em Tela (10% a 100%), não necessariamente 255.
namespace dimmer {
constexpr unsigned DIM_MS=5000,OFF_MS=3000,WAKE_MS=10000;
// Patamar intermediário: cerca de 25% do brilho escolhido.
constexpr int low(int full){return (full+2)/4;}
// Inatividade: brilho cheio até 8 s antes do tempo para apagar; depois 5 s descendo até ~25%
// e mais 3 s até apagar. A tela apaga exatamente no tempo configurado.
inline int idle(int full,unsigned idleMs,unsigned timeoutMs){
  const unsigned start=timeoutMs>DIM_MS+OFF_MS?timeoutMs-DIM_MS-OFF_MS:0;
  if(idleMs<start)return full;
  unsigned t=idleMs-start;
  const int dim=low(full);
  if(t<DIM_MS)return full-int((long long)(full-dim)*t/DIM_MS);
  t-=DIM_MS;
  if(t<OFF_MS)return dim-int((long long)dim*t/OFF_MS);
  return 0;
}
// Despertar: sobe a partir de from no ritmo de 0 a full em 10 s (de um patamar já aceso chega
// antes). Nunca devolve 0, para a tela acender e desenhar desde o primeiro instante.
inline int rise(int from,int full,unsigned ms){
  const long long v=from+(long long)full*ms/WAKE_MS;
  if(v>=full)return full;
  return v<1?1:int(v);
}
}
