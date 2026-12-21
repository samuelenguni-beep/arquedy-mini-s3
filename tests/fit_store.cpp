// Gravação do Fit na NVS: quanto cada ação grava e o que sobra depois de uma queda de energia.
// Usa o FitWire.h e o FitStore.h do firmware com uma NVS de mentira que conta os bytes gravados.
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
namespace fit {
#include "../ArquedyMini/FitWire.h"
#include "../ArquedyMini/FitStore.h"
}
// room: bytes livres para dados. Como a NVS real, a versão nova é gravada antes de
// apagar a antiga, então regravar uma chave exige espaço para o tamanho novo inteiro.
struct Nvs {
  std::map<std::string,std::vector<uint8_t>> kv;
  size_t written=0,room=SIZE_MAX;
  size_t used()const{size_t s=0;for(auto &e:kv)s+=e.second.size();return s;}
  size_t putBytes(const char *k,const void *v,size_t n){
    if(room!=SIZE_MAX&&used()+n>room)return 0;
    auto b=static_cast<const uint8_t*>(v);kv[k].assign(b,b+n);written+=n;return n;
  }
  size_t getBytes(const char *k,void *v,size_t n){
    auto it=kv.find(k);
    if(it==kv.end()||it->second.size()>n)return 0;
    memcpy(v,it->second.data(),it->second.size());return it->second.size();
  }
  size_t getBytesLength(const char *k){auto it=kv.find(k);return it==kv.end()?0:it->second.size();}
  bool remove(const char *k){return kv.erase(k)>0;}
};
static char response[3586];
static fit::Plan load(const std::string &path){
  std::ifstream f(path,std::ios::binary);assert(f);
  std::stringstream s;s<<f.rdbuf();std::string t=s.str();
  assert(t.size()<sizeof response-1);memcpy(response,t.c_str(),t.size()+1);
  fit::Plan p;int g=0;assert(fit::parse(response,p,g));return p;
}
int main(int argc,char **argv){
  using namespace fit;
  std::string dir=argc>1?argv[1]:"tests/fixtures";
  static_assert(sizeof(Row)<=52,"linha da ficha cresceu");
  static_assert(sizeof(Plan)<=2800,"ficha gravada cresceu");
  Nvs nvs;Plan ram=load(dir+"/ritmo_sync.txt");Cursor cur;
  // Ficha com 6 séries: grava só as linhas usadas (~0,6 KB), não as 48 (2,7 KB).
  assert(ram.count==6&&savePlan(nvs,ram,cur)&&nvs.written==planBytes(ram)&&nvs.written<700);
  // Duas séries confirmadas: cada uma grava só o cursor.
  nvs.written=0;
  assert(consume(nvs,ram,cur)&&consume(nvs,ram,cur));
  assert(cur.used==2&&nvs.written==2*sizeof(Cursor)&&sizeof(Cursor)<=36);
  assert(ram.count==4&&ram.left==4&&!strcmp(ram.row[0].id,"20d97792c854a93e"));
  // Queda de energia: a ficha recarregada é a mesma da RAM.
  Plan back;Cursor got;
  assert(loadPlan(nvs,back,got)&&got.used==2&&back.count==4&&back.left==4);
  assert(!memcmp(back.row,ram.row,sizeof(Row)*4));
  // Ficha nova do Ritmo com as mesmas séries: nada a gravar além dos números do painel.
  Plan same=ram;same.water+=250;
  assert(!rowsChanged(ram,same));
  // Ficha nova com outras séries: grava inteira e o cursor some.
  Plan cut=load(dir+"/ritmo_sync_cortada.txt");
  assert(rowsChanged(ram,cut));
  assert(savePlan(nvs,cut,cur)&&!cur.used&&!nvs.getBytesLength(CURSOR_KEY));
  assert(loadPlan(nvs,back,got)&&!got.used&&back.count==4&&back.left==6);
  // Queda entre gravar a ficha nova e apagar o cursor: o cursor antigo não bate e é ignorado.
  // A ficha nova ainda traz as séries 1 e 2, mas o cursor era de outra ficha (base diferente).
  Cursor stale;stale.used=2;strcpy(stale.base,"070d7647b09eb4c6");strcpy(stale.next,"20d97792c854a93e");
  nvs.putBytes(CURSOR_KEY,&stale,sizeof stale);
  assert(loadPlan(nvs,back,got)&&!got.used&&back.count==4&&!strcmp(back.row[0].id,"934aa02e101a49d2"));
  // O mesmo cursor com a base certa vale.
  strcpy(stale.base,"934aa02e101a49d2");nvs.putBytes(CURSOR_KEY,&stale,sizeof stale);
  assert(loadPlan(nvs,back,got)&&got.used==2&&back.count==2&&!strcmp(back.row[0].id,"20d97792c854a93e"));
  // Última série do lote: cursor sem próxima série.
  Plan one=cut;one.count=1;one.left=1;cur=Cursor{};
  assert(savePlan(nvs,one,cur)&&consume(nvs,one,cur)&&one.count==0&&one.left==0);
  assert(loadPlan(nvs,back,got)&&got.used==1&&back.count==0&&back.left==0);
  assert(!consume(nvs,one,cur));
  // Sem ficha gravada ou com tamanho antigo: -1 e ficha vazia.
  Nvs empty;assert(!loadPlan(empty,back,got)&&back.count==0);
  std::vector<uint8_t> old(3300,0);empty.kv[PLAN_KEY]=old;assert(!loadPlan(empty,back,got));
  // Fila: 20 confirmações seguidas gravam 3 vezes (8, 16 e quando esvazia), não 20.
  int unsaved=0,saves=0;
  for(unsigned left=19;;left--){if(ackSaveDue(left,unsaved))saves++;if(!left)break;}
  assert(saves==3&&unsaved==0);

  // Fila vazia: só o cabeçalho com vínculo e token (~100 B), não 2,1 KB.
  static_assert(sizeof(EventRow)==32,"linha da fila mudou");
  Nvs q;Outbox box;box.linked=true;box.generation=7;strcpy(box.token,"0123456789abcdef");
  assert(saveQueue(q,box)&&q.written==QUEUE_HEAD&&QUEUE_HEAD<=104);
  Outbox in;assert(loadQueue(q,in)==OK&&in.linked&&in.generation==7&&!strcmp(in.token,box.token)&&!in.count);
  // Três eventos: cabeçalho e três linhas; voltam iguais.
  for(int i=0;i<3;i++){auto &r=box.rows[box.count++];snprintf(r.id,sizeof r.id,"%016x",i+1);r.kind='s';r.qty=10+i;r.grams=20000;r.stamp=1800000000u+i;}
  q.written=0;assert(saveQueue(q,box)&&q.written==QUEUE_HEAD+3*sizeof(EventRow));
  assert(loadQueue(q,in)==OK&&in.count==3&&!memcmp(in.rows,box.rows,3*sizeof(EventRow))&&in.rows[2].qty==12);
  // Esvaziar a fila depois de enviar: lixo além de count não volta da flash.
  memmove(box.rows,box.rows+1,(--box.count)*sizeof(EventRow));
  assert(saveQueue(q,box)&&loadQueue(q,in)==OK&&in.count==2&&!in.rows[2].id[0]);
  // Fila cheia (64): o tamanho compacto é o tamanho total, e vale.
  Outbox full=box;full.count=64;assert(queueBytes(full)==sizeof(Outbox)&&saveQueue(q,full)&&loadQueue(q,in)==OK&&in.count==64);
  // Formato antigo (sempre 64 linhas) com 2 eventos: lido como WIDE, linhas extras zeradas.
  Outbox wide=box;wide.rows[5].kind='w';
  q.kv[QUEUE_KEY].assign((uint8_t*)&wide,(uint8_t*)&wide+sizeof wide);
  assert(loadQueue(q,in)==WIDE&&in.count==2&&!in.rows[5].kind&&!memcmp(in.rows,box.rows,2*sizeof(EventRow)));
  // Registros inválidos: tamanho que não bate, count demais, token sem terminador.
  q.kv[QUEUE_KEY].resize(QUEUE_HEAD+1);assert(loadQueue(q,in)==BAD&&!in.linked);
  Outbox bad=box;bad.count=65;q.kv[QUEUE_KEY].assign((uint8_t*)&bad,(uint8_t*)&bad+QUEUE_HEAD);assert(loadQueue(q,in)==BAD);
  bad=box;bad.count=0;memset(bad.token,'f',sizeof bad.token);q.kv[QUEUE_KEY].assign((uint8_t*)&bad,(uint8_t*)&bad+QUEUE_HEAD);assert(loadQueue(q,in)==BAD);
  Nvs none;assert(loadQueue(none,in)==NONE);

  // O caso da placa: NVS quase cheia, com ~1 KB utilizável e fila e ficha no formato antigo.
  // O formato antigo não consegue nem regravar a fila; o compacto cabe com folga.
  Nvs tight;Plan six=load(dir+"/ritmo_sync.txt");Cursor none2;
  tight.kv[QUEUE_KEY].assign((uint8_t*)&box,(uint8_t*)&box+sizeof box);
  tight.kv[PLAN_KEY].assign((uint8_t*)&six,(uint8_t*)&six+sizeof six);
  tight.room=tight.used()+1024;
  assert(!tight.putBytes(QUEUE_KEY,&box,sizeof box)); // o que o firmware antigo fazia
  // Migração do begin(): fila e ficha regravadas compactas, cada uma no lugar da antiga.
  assert(loadQueue(tight,in)==WIDE&&saveQueue(tight,in));
  assert(tight.getBytesLength(PLAN_KEY)==sizeof(Plan)&&loadPlan(tight,back,none2)&&back.count==6&&savePlan(tight,back,none2));
  assert(tight.used()==queueBytes(in)+planBytes(back));
  // Com o espaço liberado, uma fila de 20 eventos e uma ficha cheia cabem.
  Outbox busy=in;busy.count=20;assert(saveQueue(tight,busy));
  // Ficha gravada no formato antigo continua legível (sem perder séries) até ser regravada.
  Nvs legacy;legacy.kv[PLAN_KEY].assign((uint8_t*)&six,(uint8_t*)&six+sizeof six);
  assert(loadPlan(legacy,back,none2)&&back.count==6&&!memcmp(back.row,six.row,6*sizeof(Row)));
  // Ficha compacta com tamanho que não bate com count: rejeitada.
  legacy.kv[PLAN_KEY].assign((uint8_t*)&six,(uint8_t*)&six+planBytes(six)-1);assert(!loadPlan(legacy,back,none2));
  puts("gravacao Fit OK");
}
