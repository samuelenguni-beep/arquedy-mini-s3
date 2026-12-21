// Contrato Ritmo -> Mini: as respostas em tests/fixtures foram geradas pelo exchange() do Ritmo
// (lib/arquedy.ts). O parse() aqui é o mesmo do firmware (ArquedyMini/FitWire.h).
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
namespace fit {
#include "../ArquedyMini/FitWire.h"
}
// Mesmo buffer do Fit.h: a resposta precisa caber em 3585 bytes mais o terminador.
static char response[3586];
static std::string load(const std::string &path){
  std::ifstream f(path,std::ios::binary);
  assert(f && "fixture ausente");
  std::stringstream s;s<<f.rdbuf();return s.str();
}
static bool parseText(const std::string &text,fit::Plan &p,int &generation){
  assert(text.size()<sizeof response-1);
  memcpy(response,text.c_str(),text.size()+1);
  p=fit::Plan{};generation=-1;
  return fit::parse(response,p,generation);
}
int main(int argc,char **argv){
  std::string dir=argc>1?argv[1]:"tests/fixtures";
  fit::Plan p;int generation;
  std::string full=load(dir+"/ritmo_sync.txt");
  assert(parseText(full,p,generation));
  assert(generation==0&&p.water==0&&p.goal==2000&&p.total==0&&p.level==1&&p.days==3);
  assert(!strcmp(p.session,"f16d05ec6b29248d"));
  assert(p.left==6&&p.count==6);
  assert(!strcmp(p.message,"Semana boa: 3 treinos foco em pernas"));
  auto &r=p.row[0];
  assert(!strcmp(r.id,"934aa02e101a49d2")&&r.set==1&&r.total==3&&r.grams==22500&&r.qty==12&&r.rest==90&&!r.cardio);
  assert(!strcmp(r.name,"Supino reto"));
  assert(p.row[3].grams==40000&&p.row[3].rest==120&&!strcmp(p.row[3].name,"Supino com halteres"));
  auto &c=p.row[5];
  assert(c.cardio==1&&c.qty==20&&c.grams==0&&!strcmp(c.name,"Caminhada"));
  // Resposta cortada pelo limite: count menor, left com tudo que está aberto.
  assert(parseText(load(dir+"/ritmo_sync_cortada.txt"),p,generation));
  assert(p.count==4&&p.left==6&&!strcmp(p.row[3].id,"cb538e8aecbb2b05"));
  // Respostas quebradas não podem virar ficha.
  assert(!parseText(full.substr(0,full.rfind("end")),p,generation));
  std::string extra=full;extra.replace(extra.find("|6|6|"),5,"|6|7|");
  assert(!parseText(extra,p,generation));
  std::string badId=full;badId[badId.find("934aa02e")]='Z';
  assert(!parseText(badId,p,generation));
  assert(!parseText("revoked",p,generation));
  puts("contrato Fit OK");
}
