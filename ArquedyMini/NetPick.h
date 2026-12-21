#pragma once
// Redes Wi-Fi candidatas e a troca quando a atual não conecta.
// Incluído dentro de ui pelo Portal.h e pelo teste tests/net_pick.cpp: não inclui cabeçalhos.
struct NetList {
  static constexpr int MAX=3;
  // Sem conexão por este tempo, tenta a próxima rede (só quando há mais de uma).
  static constexpr unsigned long JOIN_MS=15000;
  const char *id[MAX]={},*pass[MAX]={};
  int count=0,pick=0;
  // Ignora nome vazio e nome repetido: a primeira ocorrência vale.
  void add(const char *ssid,const char *pw){
    if(!ssid||!*ssid||count>=MAX)return;
    for(int i=0;i<count;i++)if(!strcmp(id[i],ssid))return;
    id[count]=ssid;pass[count]=pw?pw:"";count++;
  }
  bool shouldSwitch(bool connected,unsigned long sinceJoin)const{
    return !connected&&count>1&&sinceJoin>=JOIN_MS;
  }
  void next(){if(count)pick=(pick+1)%count;}
};
