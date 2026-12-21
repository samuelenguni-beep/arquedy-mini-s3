// Bateria no GPIO 1: filtro, origem da energia (bateria ou tomada), carga, aviso, nível
// crítico e autonomia. Simula minutos de leituras a cada 2 s, como o firmware faz.
#include <cassert>
#include <cstdio>
#include "../ArquedyMini/Battery.h"
using B=Battery;
static unsigned long now=0;
// Roda "minutes" minutos com a célula indo linearmente de "from" a "to" (mV da bateria).
static void run(B &b,double minutes,int from,int to){
  const int steps=int(minutes*60000/B::SAMPLE_MS);
  for(int i=1;i<=steps;i++){
    now+=B::SAMPLE_MS;
    const int cell=from+int(long(to-from)*i/steps);
    b.add(cell/2,now);  // divisor por 2: o pino vê metade
  }
}
int main(){
  // Na tomada com a célula cheia.
  {B b;now=0;run(b,3,4200,4200);
   assert(b.valid&&b.source==B::ON_EXTERNAL&&b.external()&&!b.low()&&!b.critical(now));
   assert(b.percent()==100&&b.hoursLeft(now)==-1);
   // Tirou o cabo: queda rápida de ~60 mV e depois descendo devagar.
   run(b,1,4200,4140);run(b,2,4140,4130);
   assert(b.source==B::ON_BATTERY&&b.onBattery());
   // Ligou de novo: salto de tensão.
   run(b,1,4130,4190);
   assert(b.source==B::ON_EXTERNAL);}
  // Carregador terminou a carga: a célula cai devagar de 4,20 para 4,06 em 40 min. Fica na tomada.
  {B b;now=0;run(b,3,4200,4200);run(b,40,4200,4060);
   assert(b.source==B::ON_EXTERNAL);}
  // Só bateria a 3,90 V.
  {B b;now=0;run(b,3,3900,3895);
   assert(b.source==B::ON_BATTERY&&b.percent()>=60&&b.percent()<=65&&!b.low());}
  // Carregando uma célula baixa: salta de 3,70 para 3,82 e sobe devagar. Não volta a "bateria".
  {B b;now=0;run(b,5,3700,3695);assert(b.source==B::ON_BATTERY);
   run(b,1,3695,3820);assert(b.source==B::ON_EXTERNAL);
   run(b,40,3820,3900);assert(b.source==B::ON_EXTERNAL&&!b.critical(now));
   // Tirou o cabo carregando: queda imediata.
   run(b,2,3900,3800);assert(b.source==B::ON_BATTERY);}
  // USB sem célula: o carregador liga e desliga e a leitura salta. Nunca é bateria fraca.
  {B b;now=0;
   for(int i=0;i<400;i++){now+=B::SAMPLE_MS;b.add((i%3?3900:3000)/2,now);}
   assert(b.source==B::NO_CELL&&!b.low()&&!b.critical(now));}
  // Sem célula no conector.
  {B b;now=0;run(b,1,1200,1200);assert(b.source==B::NO_CELL&&b.external()&&!b.low()&&!b.critical(now));}
  // Aviso e nível crítico: espera 2 min após ligar, salvo perto do limite.
  {B b;now=0;run(b,1,3580,3580);assert(b.low());
   run(b,0.2,3580,3440);
   B c=b;c.mv=3440;assert(!c.critical(now));       // ainda nos 2 primeiros minutos
   run(b,1.5,3440,3440);assert(b.critical(now));    // depois dos 2 min
   B d;now=0;run(d,0.1,3250,3250);assert(d.critical(now)); // abaixo de 3,30 V age na hora
   B e;now=0;e.grace=false;run(e,0.1,3440,3440);assert(e.critical(now));} // acordou de hibernação
  // Autonomia: 100 mV em 60 min a 3,85 V -> (3850-3450)/100 = 4 h.
  {B b;now=0;run(b,61,3950,3850);
   assert(b.onBattery());
   int h=b.hoursLeft(now);assert(h>=3&&h<=4);}
  // Pouco tempo de dados: sem estimativa.
  {B b;now=0;run(b,10,3950,3930);assert(b.hoursLeft(now)==-1);}
  // Tabela de carga.
  assert(B::percentOf(4300)==100&&B::percentOf(3800)==50&&B::percentOf(3200)==0);
  assert(B::percentOf(3850)>50&&B::percentOf(3850)<65);
  puts("bateria OK");
}
