#pragma once
// Bateria lida por um divisor de tensão da própria placa (LCDWIKI ES3C28P: BAT_ADC no GPIO 9, 2:1).
// Sem dependências: o firmware entrega a leitura do pino em mV e o tempo; o teste é
// tests/battery.cpp. A placa não informa se o USB está ligado: isso é deduzido da tensão.
struct Battery {
  enum Source : unsigned char { SRC_UNKNOWN, ON_BATTERY, ON_EXTERNAL, NO_CELL };
  static constexpr int NONE_MV=2500;      // abaixo disso não há célula no conector
  static constexpr int EXT_MV=4150;       // com carregador a célula fica perto de 4,2 V
  static constexpr int BAT_MV=4000;       // abaixo disso, sem subir, é só bateria
  static constexpr int RISE_MV=25;        // subida em 5 min: carregador ligado
  static constexpr int FALL_MV=40;        // queda em 15 min sem subir: saiu da tomada
  static constexpr int WARN_MV=3600;      // ~15%: aviso e pet cansado
  static constexpr int CRITICAL_MV=3450;  // grava tudo e hiberna
  static constexpr int FLOOR_MV=3300;     // perto do reinício por tensão: age na hora
  static constexpr unsigned long SAMPLE_MS=2000,POINT_MS=60000,GRACE_MS=120000;
  static constexpr int POINTS=61;         // uma hora de pontos por minuto
  static constexpr int RAW=16,SWING_MV=300; // ~30 s de leituras; carregador sem célula oscila
  int raw[RAW]={};
  int rawCount=0;
  int divisorMilli=2000;
  int mv=0;
  bool valid=false,grace=true;
  Source source=SRC_UNKNOWN;
  unsigned long sampledAt=0,pointAt=0,startedAt=0,sourceAt=0;
  long acc=0;
  int point[POINTS]={};
  int points=0;
  // Leitura nova do pino. A média móvel (~30 s) tira as quedas rápidas do Wi-Fi transmitindo.
  void add(int pinMv,unsigned long now){
    const int cell=int(long(pinMv)*divisorMilli/1000);
    sampledAt=now;
    raw[rawCount++%RAW]=cell;
    if(rawCount>=2*RAW)rawCount=RAW;
    if(!valid){valid=true;startedAt=now;acc=long(cell)*16;pointAt=now;}
    else acc+=cell-acc/16;
    mv=int(acc/16);
    if(now-pointAt>=POINT_MS||!points){
      pointAt=now;
      if(points<POINTS)point[points++]=mv;
      else{for(int i=1;i<POINTS;i++)point[i-1]=point[i];point[POINTS-1]=mv;}
    }
    decide(now);
  }
  // Diferenca entre a maior e a menor leitura crua recente.
  int swing()const{
    const int k=rawCount<RAW?rawCount:RAW;
    if(k<2)return 0;
    int lo=raw[0],hi=raw[0];
    for(int i=1;i<k;i++){if(raw[i]<lo)lo=raw[i];if(raw[i]>hi)hi=raw[i];}
    return hi-lo;
  }
  // Menor ou maior valor dos últimos k pontos de minuto.
  int lowest(int k)const{int m=mv;for(int i=points-1;i>=0&&i>=points-k;i--)if(point[i]<m)m=point[i];return m;}
  int highest(int k)const{int m=mv;for(int i=points-1;i>=0&&i>=points-k;i--)if(point[i]>m)m=point[i];return m;}
  void set(Source s,unsigned long now){if(s!=source){source=s;sourceAt=now;}}
  void decide(unsigned long now){
    if(mv<NONE_MV||swing()>=SWING_MV){set(NO_CELL,now);return;}
    // Ligou o carregador: a tensão salta. Célula cheia na tomada: fica perto de 4,2 V.
    if(mv>=EXT_MV||mv-lowest(5)>=RISE_MV){set(ON_EXTERNAL,now);return;}
    if(source==ON_EXTERNAL){
      // Na tomada só sai por queda rápida (tirou o cabo) ou por cair abaixo de 4,0 V sem
      // subir nada em 15 min. Carregando uma célula baixa a tensão sobe devagar e fica.
      if(highest(3)-mv>=FALL_MV||(mv<BAT_MV&&points>=15&&mv-lowest(15)<=5))set(ON_BATTERY,now);
      return;
    }
    if(mv<BAT_MV||highest(15)-mv>=FALL_MV)set(ON_BATTERY,now);
  }
  bool onBattery()const{return valid&&source==ON_BATTERY;}
  bool external()const{return valid&&(source==ON_EXTERNAL||source==NO_CELL);}
  // Carga aproximada de uma célula de lítio pela tensão (sem carga pesada).
  static int percentOf(int v){
    static const int pts[][2]={{4200,100},{4100,90},{4000,80},{3900,65},{3800,50},{3750,40},
                               {3700,30},{3650,20},{3600,15},{3550,10},{3450,3},{3300,0}};
    if(v>=pts[0][0])return 100;
    for(int i=1;i<12;i++)if(v>=pts[i][0])
      return pts[i][1]+(v-pts[i][0])*(pts[i-1][1]-pts[i][1])/(pts[i-1][0]-pts[i][0]);
    return 0;
  }
  int percent()const{return valid?percentOf(mv):-1;}
  bool low()const{return valid&&source!=ON_EXTERNAL&&source!=NO_CELL&&mv<WARN_MV;}
  // Hora de gravar e hibernar. Logo após ligar espera 2 min (pode estar carregando uma
  // célula vazia), exceto perto do limite ou ao acordar de uma hibernação por bateria.
  bool critical(unsigned long now)const{
    if(!valid||source==ON_EXTERNAL||source==NO_CELL||mv>=CRITICAL_MV)return false;
    return mv<FLOOR_MV||!grace||now-startedAt>=GRACE_MS;
  }
  // Horas até o nível crítico pela queda medida só na bateria (30 a 60 min). -1 sem dados.
  int hoursLeft(unsigned long now)const{
    if(!onBattery()||now-sourceAt<30*POINT_MS)return -1;
    int span=int((now-sourceAt)/POINT_MS);
    if(span>points-1)span=points-1;
    if(span>60)span=60;
    if(span<30)return -1;
    const int drop=point[points-1-span]-mv;
    if(drop<=2)return -1;
    const long h=long(mv-CRITICAL_MV)*span/drop/60;
    return h<0?0:h>99?99:int(h);
  }
};
