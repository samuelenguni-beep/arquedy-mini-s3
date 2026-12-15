#pragma once
#include "Core.h"
namespace arq {
enum Entry { HI, LOVE, STUDY, TRAIN, TASK, BADGE, SHOP, GROW, RETURNED };
static const char* const diaryNames[]={"Novo dia","Carinho","Foco concluido","Treino","Missao feita","Conquista","Compra","Novo nivel","Reencontro"};
static const char* const badgeNames[]={"Primeiro carinho","Foco total","Dez series","Amigos","Tres dias","Nivel cinco","Dia perfeito","Colecionador"};
static const char* const gearNames[]={"Sem acessorio","Oculos","Laco","Coroa","Fones"};
static const int prices[]={0,4,6,12,8};
struct Life {
  uint32_t born=0,day=0,streak=0,coins=0,pats=0,lastSeen=0;
  uint32_t phaseUntil=0;
  uint8_t affection=0, reps=0, done=0, badges=0, owned=1, gear=0;
  uint8_t boredom=0, patience=80, curiosity=45, phase=DRY;
  uint8_t log[8]={}, count=0, size=1, lastPhrase=255, dailyXP=0;
  uint8_t sleepStart=22, wake=5;
  uint32_t age() const {return born && day>=born?day-born+1:0;}
  void entry(Entry e){
    if(count && log[0]==e)return;
    memmove(log+1,log,7);log[0]=e;if(count<8)count++;
  }
  bool calendar(uint32_t d){
    if(!d || d<=day)return false;
    if(!born)born=d;
    streak=d==day+1?streak+1:1;day=d;
    affection=reps=done=dailyXP=0;entry(HI);return true;
  }
  bool sleeping(int h)const{return h>=0 && (h>=sleepStart || h<wake);}
  const char *role(const Pet&p)const{
    if(p.focus>=3 && p.focus*4>=p.sets)return "Estudioso";
    if(p.sets>=10)return "Atleta";
    if(p.bond>=40)return "Carinhoso";
    if(pats>=12)return "Brincalhao";
    return "Aprendiz";
  }
  void minute(const Pet&p,bool active,bool sleep,uint32_t dice,int sarcasm=70){
    patience=plus(patience,4);
    boredom=plus(boredom,sleep?-5:active?-3:2);
    curiosity=plus(curiosity,active?-2:int((dice>>8)%4));
    // O pet descansa depois de pedir atenção, sem ficar preso na tristeza.
    if(boredom==100){boredom=30;curiosity=35;}
    if(curiosity==100)curiosity=30;
    if(!day && p.minutes%1440==0)dailyXP=0;
    // Old saves may have up to three hours left. Keep the record layout.
    const unsigned ceiling=phase==SWEET?8:phase==FUN?15:30;
    if(p.minutes>=phaseUntil || phaseUntil-p.minutes>ceiling){
      unsigned warmth=12+p.bond/4+(pats>15?5:0)+(p.focus>p.sets && p.focus>2?4:0);
      unsigned play=15+p.joy/8+(p.sets>8?5:0);
      unsigned weights[]={unsigned(5+sarcasm),warmth*(105-sarcasm)/45+1,play*(105-sarcasm)/45+1};
      weights[phase<=FUN?phase:DRY]=0;
      unsigned pick=dice%(weights[0]+weights[1]+weights[2]);
      phase=pick<weights[0]?DRY:pick<weights[0]+weights[1]?SWEET:FUN;
      unsigned r=dice>>10;
      phaseUntil=p.minutes+(phase==DRY?10+r%21:phase==SWEET?2+r%7:5+r%11);
    }
  }
  Mood mood(const Pet&p,int h,bool focus,bool playing)const{
    if(focus)return FOCUSED;
    if(playing)return MUSIC;
    if(sleeping(h))return ASLEEP;
    if(p.energy<18 || h==21)return SLEEPY;
    if(patience<16)return ANNOYED;
    // More and more sad minutes as boredom grows.
    if(boredom>=88 || (boredom>=68 && p.minutes%5<(boredom-63)/5))return SAD;
    if(boredom>=50)return BORED;
    if(curiosity>88)return CURIOUS;
    return Mood(phase);
  }
  bool badgesFor(const Pet&p){
    uint8_t flags=(pats>0)|((p.focus>0)<<1)|((p.sets>=10)<<2)|((p.bond>=50)<<3)|
      ((streak>=3)<<4)|((p.xp>=400)<<5)|((done==7)<<6)|((owned==31)<<7);
    if(!(flags & ~badges))return false;
    for(int i=0;i<8;i++)if((flags & ~badges)&(1<<i))coins+=2;
    badges|=flags;entry(BADGE);return true;
  }
  bool mission(Pet&p,int id){
    uint8_t bit=1u<<id;
    if(!day || (done&bit))return false;
    done|=bit;coins+=3;p.xp+=10;entry(TASK);return true;
  }
  void pat(Pet&p,bool earned,bool annoyed){
    patience=plus(patience,annoyed?-18:-3);boredom=0;curiosity=25;
    if(!earned)return;
    pats++;entry(LOVE);
    if(dailyXP<10){coins++;dailyXP++;}
    if(day && affection<3 && ++affection==3)mission(p,0);
  }
  void gym(Pet&p){
    p.sets++;entry(TRAIN);boredom=0;
    if(day && reps<5 && ++reps==5)mission(p,1);
  }
  void study(Pet&p){p.reward();coins+=2;entry(STUDY);mission(p,2);}
  bool equip(int id){
    if(id<0 || id>4)return false;
    if(!(owned&(1<<id))){
      if(coins<uint32_t(prices[id]))return false;
      coins-=prices[id];owned|=1<<id;entry(SHOP);
    }
    gear=id;return true;
  }
  const char *say(Mood m,uint32_t seed){
    static const char* const phrases[6][36]={
 {
  "Serio, hein?",
  "Serio, chefe.",
  "Serio, humano!",
  "Que honra, hein?",
  "Que honra, chefe.",
  "Que honra, humano!",
  "Ate que enfim, hein?",
  "Ate que enfim, chefe.",
  "Ate que enfim, humano!",
  "Olha so, hein?",
  "Olha so, chefe.",
  "Olha so, humano!",
  "Que novidade, hein?",
  "Que novidade, chefe.",
  "Que novidade, humano!",
  "Eu trabalho aqui, hein?",
  "Eu trabalho aqui, chefe.",
  "Eu trabalho aqui, humano!",
  "Belo dedo, hein?",
  "Belo dedo, chefe.",
  "Belo dedo, humano!",
  "Que surpresa, hein?",
  "Que surpresa, chefe.",
  "Que surpresa, humano!",
  "Tava bom quieto, hein?",
  "Tava bom quieto, chefe.",
  "Tava bom quieto, humano!",
  "Demorou, hein?",
  "Demorou, chefe.",
  "Demorou, humano!",
  "Era voce, hein?",
  "Era voce, chefe.",
  "Era voce, humano!",
  "Bateu saudade, hein?",
  "Bateu saudade, chefe.",
  "Bateu saudade, humano!"
 },
 {
  "Gosto de voce, hein?",
  "Gosto de voce, chefe.",
  "Gosto de voce, humano!",
  "Fica mais, hein?",
  "Fica mais, chefe.",
  "Fica mais, humano!",
  "Belo sorriso, hein?",
  "Belo sorriso, chefe.",
  "Belo sorriso, humano!",
  "Um abraco, hein?",
  "Um abraco, chefe.",
  "Um abraco, humano!",
  "Que alegria, hein?",
  "Que alegria, chefe.",
  "Que alegria, humano!",
  "Oi meu amigo, hein?",
  "Oi meu amigo, chefe.",
  "Oi meu amigo, humano!",
  "Adoro isso, hein?",
  "Adoro isso, chefe.",
  "Adoro isso, humano!",
  "Te esperei, hein?",
  "Te esperei, chefe.",
  "Te esperei, humano!",
  "Mais carinho, hein?",
  "Mais carinho, chefe.",
  "Mais carinho, humano!",
  "Que bom, hein?",
  "Que bom, chefe.",
  "Que bom, humano!",
  "Voltou, hein?",
  "Voltou, chefe.",
  "Voltou, humano!",
  "Tamo junto, hein?",
  "Tamo junto, chefe.",
  "Tamo junto, humano!"
 },
 {
  "De novo, hein?",
  "De novo, chefe.",
  "De novo, humano!",
  "Cocegas, hein?",
  "Cocegas, chefe.",
  "Cocegas, humano!",
  "Sua vez, hein?",
  "Sua vez, chefe.",
  "Sua vez, humano!",
  "Peguei, hein?",
  "Peguei, chefe.",
  "Peguei, humano!",
  "Aposto uma moeda, hein?",
  "Aposto uma moeda, chefe.",
  "Aposto uma moeda, humano!",
  "Vamos brincar, hein?",
  "Vamos brincar, chefe.",
  "Vamos brincar, humano!",
  "Quase, hein?",
  "Quase, chefe.",
  "Quase, humano!",
  "Errou, hein?",
  "Errou, chefe.",
  "Errou, humano!",
  "Foi por pouco, hein?",
  "Foi por pouco, chefe.",
  "Foi por pouco, humano!",
  "Vai encarar, hein?",
  "Vai encarar, chefe.",
  "Vai encarar, humano!",
  "Boa, hein?",
  "Boa, chefe.",
  "Boa, humano!",
  "Mais uma, hein?",
  "Mais uma, chefe.",
  "Mais uma, humano!"
 },
 {
  "Sem amassar, hein?",
  "Sem amassar, chefe.",
  "Sem amassar, humano!",
  "Ja entendi, hein?",
  "Ja entendi, chefe.",
  "Ja entendi, humano!",
  "Calma, hein?",
  "Calma, chefe.",
  "Calma, humano!",
  "Meu botao, hein?",
  "Meu botao, chefe.",
  "Meu botao, humano!",
  "Chega, hein?",
  "Chega, chefe.",
  "Chega, humano!",
  "Da um tempo, hein?",
  "Da um tempo, chefe.",
  "Da um tempo, humano!",
  "Vai quebrar, hein?",
  "Vai quebrar, chefe.",
  "Vai quebrar, humano!",
  "Tenho limites, hein?",
  "Tenho limites, chefe.",
  "Tenho limites, humano!",
  "Ei, hein?",
  "Ei, chefe.",
  "Ei, humano!",
  "Sem pressa, hein?",
  "Sem pressa, chefe.",
  "Sem pressa, humano!",
  "Ai, hein?",
  "Ai, chefe.",
  "Ai, humano!",
  "Pega leve, hein?",
  "Pega leve, chefe.",
  "Pega leve, humano!"
 },
 {
  "Mais cinco, hein?",
  "Mais cinco, chefe.",
  "Mais cinco, humano!",
  "To com sono, hein?",
  "To com sono, chefe.",
  "To com sono, humano!",
  "Boa noite, hein?",
  "Boa noite, chefe.",
  "Boa noite, humano!",
  "Preciso dormir, hein?",
  "Preciso dormir, chefe.",
  "Preciso dormir, humano!",
  "Que horas sao, hein?",
  "Que horas sao, chefe.",
  "Que horas sao, humano!",
  "Cade o cafe, hein?",
  "Cade o cafe, chefe.",
  "Cade o cafe, humano!",
  "Hora da soneca, hein?",
  "Hora da soneca, chefe.",
  "Hora da soneca, humano!",
  "Me deixa dormir, hein?",
  "Me deixa dormir, chefe.",
  "Me deixa dormir, humano!",
  "Ja amanheceu, hein?",
  "Ja amanheceu, chefe.",
  "Ja amanheceu, humano!",
  "Que preguica, hein?",
  "Que preguica, chefe.",
  "Que preguica, humano!",
  "Sem energia, hein?",
  "Sem energia, chefe.",
  "Sem energia, humano!",
  "Pausa, hein?",
  "Pausa, chefe.",
  "Pausa, humano!"
 },
 {
  "Sumi?, hein?",
  "Sumi?, chefe.",
  "Sumi?, humano!",
  "Que silencio, hein?",
  "Que silencio, chefe.",
  "Que silencio, humano!",
  "Opa, hein?",
  "Opa, chefe.",
  "Opa, humano!",
  "Alguem ai, hein?",
  "Alguem ai, chefe.",
  "Alguem ai, humano!",
  "Me conta algo, hein?",
  "Me conta algo, chefe.",
  "Me conta algo, humano!",
  "Ta quieto, hein?",
  "Ta quieto, chefe.",
  "Ta quieto, humano!",
  "Oi sumido, hein?",
  "Oi sumido, chefe.",
  "Oi sumido, humano!",
  "Tem novidade, hein?",
  "Tem novidade, chefe.",
  "Tem novidade, humano!",
  "E o treino, hein?",
  "E o treino, chefe.",
  "E o treino, humano!",
  "Vamos jogar, hein?",
  "Vamos jogar, chefe.",
  "Vamos jogar, humano!",
  "Cade voce, hein?",
  "Cade voce, chefe.",
  "Cade voce, humano!",
  "Me distrai, hein?",
  "Me distrai, chefe.",
  "Me distrai, humano!"
 }
};
    int group=m==SWEET?1:m==FUN || m==LAUGH?2:m==ANNOYED?3:m==SLEEPY?4:m==SAD || m==BORED?5:0;
    int i=seed%36;if(lastPhrase==36*group+i)i=(i+1)%36;
    lastPhrase=36*group+i;return phrases[group][i];
  }
};
// O registro antigo permanece intacto nas chaves a/b.
struct Save {
  uint32_t magic=0x41525104,seq=0;
  Pet pet;
  Life life;
  uint32_t crc=0;
  uint32_t checksum()const{
    const uint8_t *ptr=reinterpret_cast<const uint8_t*>(this);uint32_t c=~0u;
    for(size_t i=0;i<offsetof(Save,crc);i++){
      c^=ptr[i];for(int j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320u:0);
    }
    return ~c;
  }
  bool valid()const{return magic==0x41525104 && checksum()==crc && pet.palette<4 &&
    life.gear<5 && life.size<3 && life.count<=8 && life.phase<=FUN;}
};
inline const Save* latest(const Save&a,const Save&b){
  if(!a.valid())return b.valid()?&b:nullptr;
  return !b.valid() || int32_t(a.seq-b.seq)>0?&a:&b;
}
inline bool migrate(Save&out,const Record&a,const Record&b){
  auto old=newest(a,b);if(!old)return false;
  out.pet=old->pet;out.life.badgesFor(out.pet);return true;
}
struct Temper {
  Tick since=0,period=0;
  bool angry(Tick n){
    if(n-since>=period)period=0;
    return period!=0;
  }
  void provoke(Tick n,uint32_t random){
    if(!angry(n)){since=n;period=60000u*(1+random%3);}
  }
};
struct Acting {
  Tick began=0,last=0,interval=9000,length=0;
  Mood act=DRY;
  Mood run(Mood base,Tick now,uint32_t dice,bool wake=false){
    if(base==ANGRY){length=0;return ANGRY;}
    if(wake){act=SURPRISE;began=last=now;length=1300;}
    if(now-began<length && !wake)return act;
    if(now-last>=interval){
      last=began=now;interval=5000+((dice>>9)%15001);length=2200;
      static const Mood pool[]={WINK,LAUGH,SNEEZE,FLY,BUTTERFLY,CONFUSED,SURPRISE,
        YAWN,LOVE_EYES,PROUD,SHY,CURIOUS,WINK,LAUGH,SWEAT,ANNOYED,THINK,BORED};
      act=pool[dice%18];
      if(base==ASLEEP)act=DREAM;
      else if(base==SLEEPY)act=YAWN;
      else if(base==FOCUSED)act=THINK;
      else if(base==MUSIC)act=MUSIC;
      else if(dice%29==0)act=STAR;
      else if(base==FUN && dice%3==0)act=LAUGH;
      else if(base==SWEET && dice%3==0)act=LOVE_EYES;
      if(act==BUTTERFLY || act==FLY || act==DREAM)length=4600;
    }
    return now-began<length?act:base;
  }
};
}

