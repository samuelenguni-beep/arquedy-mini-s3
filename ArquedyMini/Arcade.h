#pragma once
#include "Core.h"
namespace arq {
static const char *const games[]={"Reflexo","Memoria","Desvio","Pedra papel tesoura","Pesca","Equilibrio","Corrida","Conta rapida","Par ou impar","Maior numero"};
static const char *const hints[]={"Direita ao acender","Repita os lados","Toque nos lados","Escolha e jogue","Direita no verde","Toque nos lados","Alterne os lados","Certo ou errado?","Esq. par Dir. impar","Toque no maior"};
struct Arcade {
  enum Phase { PICK,PLAY,RESULT } phase=PICK;
  int id=0,score=0,round=0,x=0,y=0,z=0,choice=0;
  Tick start=0,last=0,wait=0;
  uint32_t pattern=0;
  bool won=false,paid=false,record=false;
  void finish(bool win){phase=RESULT;won=win;}
  void question(uint32_t r,Tick n){
    x=1+r%19;y=1+(r>>8)%19;z=x+y+((r>>16)&1?0:((r>>17)&1?2:-1));last=n;
  }
  void begin(Tick n,uint32_t r){
    phase=PLAY;start=last=n;pattern=r;wait=1500+r%2900;round=score=choice=0;
    x=y=z=0;won=paid=record=false;
    if(id==1)round=2;
    if(id==2){y=r&1;wait=1400;}
    if(id==5){x=50;y=r&1?2:-2;}
    if(id==7)question(r,n);
    if(id>=8){x=1+r%90;y=1+(r>>9)%90;if(x==y)y++;}
  }
  int cue(Tick n) const {
    int pos=(n-last)/680;
    if(pos>=round)return -1;
    return (n-last)%680<470?int((pattern>>pos)&1):2;
  }
  int fish(Tick n)const{int v=(n-start)/11%200;return v>100?200-v:v;}
  void pause(Tick delta){start+=delta;last+=delta;}
  void tick(Tick n,uint32_t r,Event e){
    if(phase!=PLAY)return;
    bool tap=e==A || e==B;int b=e==B;Tick dt=n-start;
    switch(id){
      case 0:
        if(dt>wait+1500 || (tap && dt<wait))finish(false);
        else if(tap){score=1501-int(dt-wait);finish(b);}
        break;
      case 1:
        if(cue(n)>=0)return;
        if(n-last>uint32_t(round*680+9000)){finish(false);return;}
        if(tap){
          if(b!=int((pattern>>choice)&1)){finish(false);return;}
          if(++choice==round){score=round;choice=0;last=n;if(++round>9)finish(true);}
        }break;
      case 2:
        if(tap)x=b;
        if(n-last>=wait){
          if(x==y){finish(false);break;}
          if(++score==12){finish(true);break;}
          last=n;wait-=65;y=(r>>8)&1;
        }break;
      case 3:
        if(e==A)choice=(choice+1)%3;
        if(e==B){
          y=r%3;x=choice;int d=(x+3-y)%3;
          if(d==1)score++;else if(d==2)z++;
          round++;if(score==3 || z==3)finish(score==3);
        }break;
      case 4:
        if(dt>15000){finish(false);break;}
        if(tap){
          int dist=fish(n)-50;if(dist<0)dist=-dist;
          if(!b || dist>13)finish(false);
          else {score+=14-dist;if(++round==3)finish(true);}
        }break;
      case 5:
        if(tap){x+=b?11:-11;}
        if(n-last>=100){last=n;x+=y;if((r%21)==0)y=-y;}
        score=dt/100;if(x<8 || x>92)finish(false);else if(dt>=12000)finish(true);
        break;
      case 6:
        if(dt>=10000){finish(false);break;}
        if(tap && b==(round%2)){
          if(++round==24){score=10001-dt;finish(true);}
        }break;
      case 8:case 9:
        if(n-last>3000){finish(false);break;}
        if(tap){
          if(b!=(id==8?x%2:int(y>x))){finish(false);break;}
          score+=5+(3000-(n-last))/200;
          if(++round==8)finish(true);
          else{last=n;x=1+r%90;y=1+(r>>9)%90;if(x==y)y++;}
        }break;
      case 7:
        if(n-last>4500){finish(false);break;}
        if(tap){
          if((x+y==z)!=(!b)){finish(false);break;}
          score+=5+(4500-(n-last))/250;
          if(++round==6)finish(true);else question(r,n);
        }break;
    }
  }
};
struct DayStats {uint32_t day=0;uint16_t focusMin=0,sets=0,play=0,cups=0;};
struct Session {uint32_t date=0,seconds=0;uint16_t sets=0,pad=0;};
struct Plus {
  uint32_t seq=0,week=0,wins=0,rewards=0,observed=0;
  uint16_t best[8]={},weekPoints=0,goal=50;
  uint8_t prizes=0,sarcasm=70,portable=0,autoCycle=0,style=0,unlocked=1,weekly=0,notify=0;
  uint8_t hours[6]={},badges=0,custom=0;
  char name[17]="Arquedy",notes[3][21]={"Acordar","Pausa","Descansar"};
  DayStats history[30];
  Session sessions[10];
  uint32_t crc=0;
  uint32_t sum()const{
    uint32_t c=~0u;auto d=reinterpret_cast<const uint8_t*>(this);
    for(size_t i=0;i<offsetof(Plus,crc);i++){
      c^=d[i];for(int j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320u:0);
    }return ~c;
  }
  bool valid() const{
    if(!seq || crc!=sum() || style>3 || sarcasm>100 || name[16] || !goal || goal>600)return false;
    for(auto &a:notes)if(a[20])return false;
    for(int i=0;i<8;i++)if(best[i]>20000)return false;
    return true;
  }
  void date(uint32_t day){
    if(!day || history[0].day>=day)return;
    if(history[0].day)memmove(history+1,history,29*sizeof(DayStats));
    history[0]=DayStats{};history[0].day=day;prizes=0;
    uint32_t w=(day+3)/7;
    if(w!=week){week=w;weekly=0;weekPoints=0;}
  }
  void finishWorkout(uint32_t seconds,uint16_t sets){
    memmove(sessions+1,sessions,9*sizeof(Session));
    sessions[0].date=history[0].day;sessions[0].seconds=seconds;sessions[0].sets=sets;
  }
  bool pay(Arcade &a,Pet &pet,uint32_t &wallet){
    if(a.phase!=Arcade::RESULT || a.paid)return false;
    a.paid=true;
    if(!a.won){pet.joy=plus(pet.joy,-1);return false;}
    // Par ou impar e Maior numero nao tem recorde gravado (best tem 8 posicoes).
    if(a.id<8 && a.score>best[a.id]){best[a.id]=a.score;a.record=true;}
    wins++;history[0].play++;weekPoints++;
    pet.joy=plus(pet.joy,6);
    if(prizes<8){prizes++;pet.xp+=10;wallet+=2;rewards++;return true;}
    return false;
  }
  int weeklyBonus(){
    if(week && !weekly && weekPoints>=12){weekly=1;return 10;}
    return 0;
  }
  void observe(int h){
    if(h<0 || h>23)return;
    if(hours[h/4]>240)for(auto &v:hours)v/=2;
    hours[h/4]++;observed++;
  }
  int favorite()const{int k=0;for(int i=1;i<6;i++)if(hours[i]>hours[k])k=i;return k;}
};
}

