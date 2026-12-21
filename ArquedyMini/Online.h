#pragma once
// Included by App.h inside ui, after the portal and power controls.
#if ARQ_WEB
namespace online {
using namespace feeds;
// Diagnostic build. Only the existing completion signal publishes worker data.
struct Report {
  const char *stage="Aguardando";
  int code=0;
  uint16_t freeK=0,blockK=0;
  void set(const char *s,int v=0){stage=s;code=v;}
};
Report pendingReport;
// Menor RAM livre e menor bloco vistos com a conexão HTTPS aberta (TLS já negociado).
// Só na RAM: zera ao reiniciar e nunca grava na flash. 0 = nenhuma conexão ainda.
std::atomic<uint32_t> httpsFree{0},httpsBlock{0};
void sampleHttps(){
  uint32_t f=ESP.getFreeHeap(),b=ESP.getMaxAllocHeap(),o=httpsFree.load();
  if(!o||f<o)httpsFree.store(f);
  o=httpsBlock.load();
  if(!o||b<o)httpsBlock.store(b);
}
struct Cache {
  Report report;
  Batch data;
  Tick at=0,attempt=0;
  bool valid=false,failed=false;
};
Cache cache[TOTAL];
const Tick periods[]={900000,21600000,3600000,1800000};
std::atomic<int> completed{0}; // 1 success, -1 failure. Single producer.
int current=-1,manual=-1;
Tick lastRequest=0,lastWarning=0;
bool rainPending=false;
#ifdef ARQ_API_URL
char city[17]="";
char *body=nullptr;
bool retry=false;
void publish(Tick n,bool success){
  cJSON *doc=success?cJSON_ParseWithOpts(body,nullptr,true):nullptr;
  delete[] body;body=nullptr;
  bool valid=summary::valid(doc);
  if(success && !valid)pendingReport.set("Formato API");
  retry=false;
  rainPending=false;
  for(int i=0;i<TOTAL;i++){
    Cache &slot=cache[i];
    slot.report=pendingReport;slot.attempt=n;
    unsigned age=0;
    if(valid && summary::read(doc,i,slot.data,age,slot.failed)){
      slot.valid=true;slot.at=n-age*1000u;
      if(i==WEATHER){
        strcpy(city,summary::field(doc,"city")->valuestring);
        rainPending=slot.data.rain && (!lastWarning || n-lastWarning>=3600000);
      }
    }else{
      slot.failed=true;
      if(valid)slot.report.set("Fonte ausente",i);
    }
    retry|=slot.failed;
  }
  cJSON_Delete(doc);
}
#else
const char *const city=ARQ_CITY;
Batch result;
#endif
std::atomic<bool> pauseFetch{false};
bool interrupted(){return pauseFetch || phone::protecting(millis());}
#ifndef ARQ_API_URL
const char *const api[]={
  "https://api.open-meteo.com/v1/forecast?" ARQ_COORDS
  "&current=temperature_2m,weather_code&hourly=precipitation_probability,precipitation,temperature_2m&forecast_hours=6&timezone=America%2FSao_Paulo",
  "https://site.api.espn.com/apis/site/v2/sports/soccer/all/teams/2026/schedule?lang=pt&region=br&fixture=true",
  "https://site.api.espn.com/apis/site/v2/sports/soccer/all/teams/2026/schedule?lang=pt&region=br",
  "https://g1.globo.com/rss/g1/"
};
#endif
// Keep the transport detail before client cleanup discards the TLS context.
struct OpenError {
  esp_err_t cause=ESP_OK;
  int tls=0,flags=0,socketError=0;
  void describe(Report &r,esp_err_t opened)const{
    if(opened!=ESP_ERR_HTTP_CONNECT){r.set("Abrir HTTPS",opened);return;}
    // ESP-TLS may report the magnitude of a negative mbedTLS error.
    const int mbed=tls>0?-tls:tls;
    int detail=tls?tls:(socketError>0?socketError:cause);
    if(cause==ESP_ERR_ESP_TLS_CANNOT_RESOLVE_HOSTNAME)r.set("Falha DNS",cause);
    else if(flags || mbed==MBEDTLS_ERR_X509_CERT_VERIFY_FAILED)
      r.set("Certificado TLS",flags?flags:tls);
    else if(cause==ESP_ERR_NO_MEM || mbed==MBEDTLS_ERR_SSL_ALLOC_FAILED ||
            mbed==MBEDTLS_ERR_X509_ALLOC_FAILED || socketError==ENOMEM)
      r.set("RAM no HTTPS",detail);
    else if(cause==ESP_ERR_ESP_TLS_CONNECTION_TIMEOUT || mbed==MBEDTLS_ERR_SSL_TIMEOUT ||
            socketError==ETIMEDOUT)r.set("Tempo esgotado",detail);
    else if(mbed==MBEDTLS_ERR_X509_FATAL_ERROR)r.set("Erro X509",detail);
    else if(tls)r.set("Negociacao TLS",tls);
    else if(socketError>0)r.set("Socket TCP",socketError);
    else if(cause==ESP_ERR_ESP_TLS_FAILED_CONNECT_TO_HOST)r.set("Conexao TCP",cause);
    else if(cause>0)r.set("Transporte TLS",cause);
    else r.set("Abrir HTTPS",opened);
  }
};
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(5,5,0)
esp_err_t captureDisconnect(esp_http_client_event_t *event){
  if(event->event_id==HTTP_EVENT_DISCONNECTED && event->data && event->user_data){
    auto *e=static_cast<OpenError*>(event->user_data);
    if(!e->cause && !e->tls && !e->flags)
      e->cause=esp_tls_get_and_clear_last_error(static_cast<esp_tls_error_handle_t>(event->data),&e->tls,&e->flags);
  }
  return ESP_OK;
}
#endif
bool download(Source id,int year){
#ifdef ARQ_API_URL
#ifndef ARQ_API_TOKEN
  pendingReport.set("Falta token API");return false;
#else
  if(!*ARQ_API_TOKEN){pendingReport.set("Falta token API");return false;}
#endif
  const char *url=ARQ_API_URL;
  if(strncmp(url,"https://",8)){pendingReport.set("API exige HTTPS");return false;}
#else
  char url[320];
  if(id==RESULTS)snprintf(url,sizeof url,"%s&season=%d",api[id],year);
  else snprintf(url,sizeof url,"%s",api[id]);
  Reader *reader=nullptr;
#endif
  OpenError err;
  esp_err_t opened=ESP_OK;
  esp_http_client_config_t options={};
  options.url=url;options.crt_bundle_attach=esp_crt_bundle_attach;
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(5,5,0)
  options.event_handler=captureDisconnect;options.user_data=&err;
#endif
  options.timeout_ms=12000;options.disable_auto_redirect=true;
  options.buffer_size=1536;options.buffer_size_tx=768;
  options.user_agent="ArquedyMini/0.9.3";
  auto client=esp_http_client_init(&options);
  bool ok=false;
  if(!client)pendingReport.set("Cliente HTTPS");
  if(client && !interrupted()){
    esp_http_client_set_header(client,"Accept-Encoding","identity");
#if defined(ARQ_API_URL) && defined(ARQ_API_TOKEN)
    if(esp_http_client_set_header(client,"Authorization","Bearer " ARQ_API_TOKEN)!=ESP_OK){
      pendingReport.set("Token API");esp_http_client_cleanup(client);return false;
    }
#endif
    pendingReport.freeK=ESP.getFreeHeap()/1024;
    pendingReport.blockK=ESP.getMaxAllocHeap()/1024;
    opened=esp_http_client_open(client,0);
    if(opened==ESP_ERR_HTTP_CONNECT){
      err.socketError=esp_http_client_get_errno(client);
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5,5,0)
      err.cause=esp_http_client_get_and_clear_last_tls_error(client,&err.tls,&err.flags);
#endif
    }
    if(opened==ESP_OK){
      sampleHttps();
      esp_http_client_set_timeout_ms(client,5500);
      auto length=esp_http_client_fetch_headers(client);
      int status=esp_http_client_get_status_code(client);
      if(length<0)pendingReport.set("Cabecalho",int(length));
      else pendingReport.set("HTTP",status);
#ifdef ARQ_API_URL
      if(status==401)pendingReport.set("Token recusado",status);
      else if(status==403)pendingReport.set("Acesso negado",status);
      else if(status==503)pendingReport.set("API sem dados",status);
      // Gunicorn sends Content-Length. Also support chunked proxies.
      if(status==200 && !interrupted()){
        if(length>summary::limit)pendingReport.set("Limite API",int(length));
        else if(!(body=new(std::nothrow) char[summary::limit+1]))pendingReport.set("RAM API");
        else{
          int size=0;
          Tick start=millis();
          while(size<summary::limit && !interrupted() && millis()-start<15000){
            int got=esp_http_client_read(client,body+size,summary::limit-size);
            if(got<=0)break;
            size+=got;
            if(length>0 && size==length)break;
          }
          body[size]=0;
          ok=size>0 && !memchr(body,0,size) && esp_http_client_is_complete_data_received(client);
          pendingReport.set(ok?"Dados OK":"API incompleta",size);
        }
      }
#else
      // Do not compete with the TLS handshake for a contiguous reader buffer.
      if(status==200 && !interrupted()){
        reader=new(std::nothrow) Reader(id);
        if(!reader)pendingReport.set("RAM leitor",int(ESP.getMaxAllocHeap()));
      }
      if(reader){
        char buf[512];
        Tick start=millis();
        int size=0,lastRead=0;
        while(!interrupted() && size<700000 && millis()-start<15000 && !reader->broken && !reader->done()){
          int n=esp_http_client_read(client,buf,sizeof buf);
          lastRead=n;if(n<=0)break;
          for(int i=0;i<n;i++)reader->push(buf[i]);
          size+=n;
          if(size%8192<512)delay(1);
        }
        ok=reader->finish();
        if(ok){result=reader->out;pendingReport.set("Dados OK",size);}
        else if(reader->broken)pendingReport.set("Formato",size);
        else if(lastRead<0)pendingReport.set("Erro leitura",lastRead);
        else if(millis()-start>=15000)pendingReport.set("Tempo leitura",size);
        else if(size>=700000)pendingReport.set("Limite bytes",size);
        else if(!size)pendingReport.set("Corpo vazio");
        else pendingReport.set("Dados invalidos",size);
      }
#endif
      sampleHttps();
      esp_http_client_close(client);
    }
  }
  if(client)esp_http_client_cleanup(client);
  if(opened!=ESP_OK)err.describe(pendingReport,opened);
#ifndef ARQ_API_URL
  delete reader;
#endif
  return ok;
}
template<size_t N> bool postSnapshot(const char *url,const char *auth,const char *payload,char (&response)[N]){
  esp_http_client_config_t opts={};
  opts.url=url;opts.crt_bundle_attach=esp_crt_bundle_attach;
  opts.timeout_ms=6500;opts.disable_auto_redirect=true;opts.method=HTTP_METHOD_POST;
  auto client=esp_http_client_init(&opts);
  if(!client)return false;
  int len=strlen(payload);
  bool ok=false;
  if(esp_http_client_set_header(client,"Authorization",auth)==ESP_OK &&
     esp_http_client_set_header(client,"Content-Type","text/plain")==ESP_OK &&
     esp_http_client_open(client,len)==ESP_OK){
    sampleHttps();
    if(esp_http_client_write(client,payload,len)==len && esp_http_client_fetch_headers(client)>=0 &&
       esp_http_client_get_status_code(client)==200){
      int k=esp_http_client_read_response(client,response,sizeof response-1);
      if(k>0 && k<int(sizeof response)-1 && esp_http_client_is_complete_data_received(client)){
        response[k]=0;ok=true;
      }
    }
    sampleHttps();
    esp_http_client_close(client);
  }
  esp_http_client_cleanup(client);
  return ok;
}
#include "AgendaSync.h"
#include "PersonaSync.h"
void worker(void* param){
#if defined(ARQ_API_URL) && defined(ARQ_API_TOKEN)
  if((intptr_t)param==TOTAL+2){
    bool ok=postSnapshot(fit::url,"Bearer " ARQ_API_TOKEN,fit::request,fit::response);
    completed.store(ok?1:-1);
    vTaskDelete(nullptr);return;
  }
#endif
#if defined(ARQ_LIFE_URL) && defined(ARQ_LIFE_TOKEN)
  if((intptr_t)param==TOTAL+1){
    bool ok=postSnapshot(ARQ_LIFE_URL,"Bearer " ARQ_LIFE_TOKEN,letters::payload,letters::response);
    completed.store(interrupted()?-2:ok?1:-1);
    vTaskDelete(nullptr);return;
  }
#endif
#if defined(ARQ_AGENDA_URL) && defined(ARQ_AGENDA_TOKEN)
  if((intptr_t)param==TOTAL){
    bool ok=cloud::exchange();
    completed.store(interrupted()?-2:ok?1:-1);
    vTaskDelete(nullptr);return;
  }
#endif
  Source id=Source((intptr_t)param);
  time_t now=time(nullptr);struct tm d={};localtime_r(&now,&d);
  int year=d.tm_year+1900;
  bool ok=download(id,year);
#ifndef ARQ_API_URL
  if(ok && !interrupted() && id==RESULTS && !result.count)ok=download(id,year-1);
#endif
  completed.store(interrupted()?-2:ok?1:-1);
  vTaskDelete(nullptr);
}
void request(int id,Tick n){
  if(current==id || busyWeb(n)){notice("Aguarde...",DRY,n);return;}
  if(!onlineMode)networkBegin();
  manual=id;notice("Solicitado",CURIOUS,n,1000);
}
void tick(Tick n){
  if(fetchBusy && ((ARQ_BLE && page==PAIR) || phone::protecting(n)))pauseFetch=true;
  int outcome=completed.exchange(0);
  if(outcome && current==TOTAL+2){
    fit::accept(outcome>0,n);current=-1;fetchBusy=false;lastRequest=n;return;
  }
  if(outcome==-2){
#ifdef ARQ_API_URL
    delete[] body;body=nullptr;
#endif
    current=-1;fetchBusy=false;lastRequest=n;
    return;
  }
#if defined(ARQ_AGENDA_URL) && defined(ARQ_AGENDA_TOKEN)
  if(outcome && current==TOTAL){
    cloud::accept(outcome>0);
    current=-1;fetchBusy=false;lastRequest=n;return;
  }
#endif
#if defined(ARQ_LIFE_URL) && defined(ARQ_LIFE_TOKEN)
  if(outcome && current==TOTAL+1){
    letters::accept(outcome>0,n);
    current=-1;fetchBusy=false;lastRequest=n;return;
  }
#endif
  if(outcome && current>=0){
#ifdef ARQ_API_URL
    publish(n,outcome>0);
#else
    Cache& slot=cache[current];slot.report=pendingReport;slot.failed=outcome<0;slot.attempt=n;
    if(outcome>0){
      slot.valid=true;slot.data=result;slot.at=n;
      if(current==WEATHER)rainPending=result.rain && (!lastWarning || n-lastWarning>=3600000);
    }
#endif
    current=-1;fetchBusy=false;lastRequest=n;
  }
#ifdef ARQ_API_URL
  for(int i=0;i<TOTAL;i++){
    Cache &slot=cache[i];
    if(slot.valid && n-slot.at>=2*periods[i]){
      slot.valid=false;slot.failed=true;slot.data.count=0;
      slot.report.set("Dados vencidos",i);
    }
  }
#endif
  if(rainPending && n-cache[WEATHER].at>900000)rainPending=false;
  if(rainPending && page==FACE && !assist.pending && phone::pin<0 && !life.sleeping(hour) &&
     n-noticed>=duration){
    rainPending=false;lastWarning=n;bell("Chuva possivel em 1h",n);
  }
  if(phone::protecting(n) || fetchBusy || !wifi || !onlineMode || ap || !synced || time(nullptr)<1700000000 ||
     busyWeb(n) || n<5000 || n-lastRequest<1400 || page==GAMES || (ARQ_BLE && page==PAIR) ||
     page==POWER_OFF || page==HIBERNATE || phone::pin>=0 || (phone::linked() && !phone::secure))return;
  int id=manual;
#ifdef ARQ_API_URL
  if(id<0 && (!cache[WEATHER].attempt || n-cache[WEATHER].attempt>=(retry?300000:periods[WEATHER])))id=WEATHER;
#else
  if(id<0){
    for(int i=0;i<TOTAL;i++){
      const Cache& s=cache[i];
      if(!s.attempt || n-s.attempt>=(s.failed?300000:periods[i])){id=i;break;}
    }
  }
#endif
#if defined(ARQ_AGENDA_URL) && defined(ARQ_AGENDA_TOKEN)
  if(id<0 && cloud::wants(n)){cloud::prepare(n);id=TOTAL;}
#endif
#if defined(ARQ_LIFE_URL) && defined(ARQ_LIFE_TOKEN)
  if(id<0 && letters::wants(n)){letters::prepare(n);id=TOTAL+1;}
#endif
  if(id<0 && fit::prepare(n))id=TOTAL+2;
  if(id<0)return;
  manual=-1;
  if(ESP.getFreeHeap()<112000)freeFrame();
  pauseFetch=false;current=id;fetchBusy=true;
  pendingReport=Report{};
  pendingReport.set("Iniciando");
  unsigned heap=ESP.getFreeHeap();
  if(heap<67000){pendingReport.set("RAM livre",int(heap));completed=-1;return;}
  unsigned block=ESP.getMaxAllocHeap();
  if(block<18000){pendingReport.set("Bloco RAM",int(block));completed=-1;return;}
  if(xTaskCreate(worker,"arq_web",12288,(void*)(intptr_t)id,1,nullptr)!=pdPASS){
    pendingReport.set("Criar tarefa");completed=-1;
  }
}
int indexForPage(){
  return page==LOCAL_WEATHER?WEATHER:page==HEADLINES?NEWS:cursor>=3?RESULTS:NEXT;
}
void actionFeed(Event e,Tick n){
  if(e==A){
    if(page==FOOTBALL){
      int next=(cursor+1)%6;
      int id=next>=3?RESULTS:NEXT;
      if(next%3 && next%3>=cache[id].data.count)next=id==NEXT?3:0;
      cursor=next;
    }else {int count=cache[indexForPage()].data.count;cursor=count?(cursor+1)%count:0;}
  }
  if(e==B)request(indexForPage(),n);
}
void drawFeed(Tick n){
  int id=indexForPage();auto &slot=cache[id];char line[42];
  int idx=page==FOOTBALL?cursor%3:cursor;
  if(idx>=slot.data.count)idx=0;
  const char *sub=id==WEATHER?(*city?city:"Clima"):id==NEXT?"Proximos":id==RESULTS?"Resultados":"g1";
  snprintf(line,sizeof line,"%s %d/%d",sub,slot.data.count?idx+1:0,slot.data.count);
  textLine(line,24,gold);
  if(slot.valid && slot.data.count){
    auto& card=slot.data.list[idx];
    if(id==NEWS){
      // Bounded, paginated summary, 4 lines per page.
      char group[320];snprintf(group,sizeof group,"%s. %s",card.title,card.detail);
      size_t offset=0;int starts[22]={},rows=0;
      while(group[offset] && rows<21){
        starts[rows++]=offset;
        size_t k=0;while(k<20 && group[offset+k])k++;
        if(k==20 && group[offset+k] && group[offset+k]!=' '){
          size_t j=k;while(j && group[offset+j]!=' ')--j;if(j)k=j;
        }
        offset+=k;while(group[offset]==' ')offset++;
      }
      starts[rows]=offset;
      int cluster=((n-lastInput)/6200)%((rows+3)/4);
      for(int j=0;j<4 && 4*cluster+j<rows;j++){
        int r=4*cluster+j;
        snprintf(line,sizeof line,"%.*s",int(starts[r+1]-starts[r]>20?20:starts[r+1]-starts[r]),group+starts[r]);
        textLine(line,37+j*12,r==0?cyan:white);
      }
      snprintf(line,sizeof line,"%d/%d",cluster+1,(rows+3)/4);textLine(line,84,muted);
    }else{
      scroll(card.title,42,n-lastInput);scroll(card.detail,61,n-lastInput);
      textLine(id==WEATHER?(slot.data.rain && n-slot.at<900000?"Risco de chuva":"Open-Meteo"):"ESPN / UTC-3",80,cyan);
    }
  }else if(slot.valid)textLine("Sem jogos",52);
  else{
    const char *why=nullptr;
    if(current==id)why="Consultando...";
    else if(ap)why="Rede de config.";
    else if(!onlineMode)why=netNap?"WiFi em repouso":"WiFi desligado";
    else if(!wifi)why="Sem WiFi";
    else if(!synced || time(nullptr)<1700000000)why="Sem hora valida";
    else if(busyWeb(n))why="Painel / OTA";
    else if(phone::protecting(n) || (phone::linked() && !phone::secure))why="Espera Bluetooth";
    else if(fetchBusy)why="Outra consulta";
    else if(!slot.failed || manual==id)why="Na fila";
    textLine(why?why:slot.report.stage,43,gold);
    if(!why){
      snprintf(line,sizeof line,"Valor %d",slot.report.code);
      textLine(line,58);
    }
    if(!why && slot.report.freeK)
      snprintf(line,sizeof line,"Pre TLS %u / %u",unsigned(slot.report.freeK),unsigned(slot.report.blockK));
    else snprintf(line,sizeof line,"RAM %u / %u",unsigned(ESP.getFreeHeap()/1024),unsigned(ESP.getMaxAllocHeap()/1024));
    textLine(line,75,cyan);
  }
  snprintf(line,sizeof line,"%s%lum",slot.failed?"Falhou / ha ":"Ha ",(unsigned long)((n-slot.at)/60000));
  const char *status=(!onlineMode && !netNap)?"WiFi desligado":!wifi&&!netNap?"Sem WiFi":
    !synced?"Aguardando hora":current==id?"Atualizando...":manual==id?"Na fila":
    slot.valid?line:slot.failed?"Falha. Tente de novo":netNap?"WiFi em repouso":"Aguardando";
  textLine(status,96,slot.failed?gold:muted);textLine("Toque em Atualizar",112);
}
}
#endif
