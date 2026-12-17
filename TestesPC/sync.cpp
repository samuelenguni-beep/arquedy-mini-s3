#include "App.h"
#include <cassert>
#define ARQ_AGENDA_TOKEN "12345678901234567890123456789012"
#define ARQ_AGENDA_URL "https://example.invalid/v1/agenda/sync"
namespace ui {
#include "AgendaSync.h"
}
int main(){
  using namespace ui;
  appBegin();
  cloud::prepare(1000);
  assert(!strcmp(cloud::payload,"0\n"));
  strcpy(cloud::response,"1|2100000000|1|2|0|20|Teste | S3");
  memory.fail="agenda2";cloud::accept(true);
  assert(!cloud::success && !agenda.remote && !agenda.count);
  memory.fail="";cloud::accept(true);
  assert(agenda.remote==1 && agenda.count==1 && agenda.items[0].lead==20);
  agenda={};loadAgenda();
  cloud::accept(true);
  assert(agenda.remote==1 && agenda.count==1);
  cloud::prepare(2000);
  assert(!strcmp(cloud::payload,"1\nA|2100000000|Teste | S3\n"));
  assert(agenda.resolve(0,false,2100000100));
  cloud::prepare(3000);
  assert(!strcmp(cloud::payload,"1\nD|2100000100|Teste | S3\n"));
  strcpy(cloud::response,"2|2100000000|3|2|0|20|Invalido");
  cloud::accept(true);assert(!cloud::success && agenda.remote==1 && !agenda.count);
  strcpy(cloud::response,"0");cloud::accept(true);assert(cloud::success);
  puts("OK: sincronizacao, protocolo, reentrega, falha de memoria e reinicio");
}
