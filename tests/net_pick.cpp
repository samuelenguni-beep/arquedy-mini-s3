// Escolha entre as redes Wi-Fi do Mini: rede salva pelo painel, ARQ_SSID e ARQ_SSID2.
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../ArquedyMini/NetPick.h"
int main(){
  NetList n;
  n.add("","x");n.add(nullptr,"x");
  assert(n.count==0&&!n.shouldSwitch(false,60000));
  n.add("Casa","senha-casa");
  // Uma rede só: nunca troca, o Wi-Fi reconecta sozinho na mesma.
  assert(n.count==1&&!n.shouldSwitch(false,60000));
  n.add("Casa","outra");n.add("Celular",nullptr);n.add("Trabalho","t");n.add("Quarta","q");
  assert(n.count==3&&!strcmp(n.pass[0],"senha-casa")&&!strcmp(n.pass[1],""));
  assert(!n.shouldSwitch(true,60000));
  assert(!n.shouldSwitch(false,NetList::JOIN_MS-1));
  assert(n.shouldSwitch(false,NetList::JOIN_MS));
  n.next();assert(n.pick==1&&!strcmp(n.id[n.pick],"Celular"));
  n.next();n.next();assert(n.pick==0);
  puts("redes Wi-Fi OK");
}
