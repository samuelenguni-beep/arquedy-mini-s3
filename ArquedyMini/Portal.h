#pragma once
// Incluido dentro de ui. O servidor roda no mesmo loop que o menu.
#if ARQ_WEB
#ifndef ARQ_SSID2
#define ARQ_SSID2 ""
#define ARQ_PASSWORD2 ""
#endif
#include "NetPick.h"
WebServer http(80);
bool fetchBusy=false;
Tick lastHttp=0,ntpAt=0,offlineAt=0;
bool netNap=false,ntpDone=false;
std::atomic<bool> gotNtp{false};
void timeReceived(struct timeval*){gotNtp=true;}
String question;Tick questionAt=0;
char panelKey[12]={},hotKey[12]={},inbox[81]={};
bool ap=false,webRunning=false,onlineMode=true,uploading=false,uploaded=false;
Tick restartAt=0,otaAt=0,apSince=0,backoff=0;
bool busyWeb(Tick n){
  return uploading || uploaded || restartAt || (otaAt && n-otaAt<60000);
}
void stopNet(){
  if(webRunning)http.stop();
  webRunning=false;WiFi.mode(WIFI_OFF);onlineMode=wifi=ap=false;
}
unsigned failures=0;
const char* fields[]={"X-Arq"};
String clean(String s,int maxLen=20){
  String out;
  for(unsigned i=0;i<s.length() && out.length()<unsigned(maxLen);i++){
    unsigned char c=s[i];
    if(c>=128 && c<192)continue;
    out+=char(c>=32 && c<127 && c!=34 && c!=92 && c!=60 && c!=62 ?c:'?');
  }return out;
}
String quote(String s){return String(char(34))+clean(s,240)+char(34);}
void reply(int code,String t){http.sendHeader("Cache-Control","no-store");http.send(code,"text/plain; charset=utf-8",t);}
bool auth(){
  lastHttp=millis();
  if(!panelKey[0] || (backoff && millis()-backoff<30000))return false;
  if(http.header("X-Arq")==panelKey){failures=0;return true;}
  if(++failures>=6){backoff=millis();failures=0;}return false;
}
bool guard(){if(auth())return true;reply(403,"Confira o codigo ou aguarde 30 s");return false;}
int number(String field,int lo,int hi){
  String s=http.arg(field);if(!s.length() || s.length()>6)return -1;
  for(unsigned i=0;i<s.length();i++)if(!isDigit(s[i]))return -1;
  int n=s.toInt();return n>=lo && n<=hi?n:-1;
}
// Com a bateria fraca a atualizacao pelo painel fica bloqueada (queda no meio corrompe a imagem).
bool canOTA(){return !(ARQ_BATTERY_GUARD&&battery.low())&&esp_ota_get_next_update_partition(nullptr)!=nullptr;}
void rebootSoon(){restartAt=millis();if(!restartAt)restartAt=1;}
void statusJson(){
  if(!guard())return;
  String out;out.reserve(3000);out="{";
  auto add=[&](String k,String v){out+=quote(k)+":"+v+",";};
  auto num=[&](String k,uint32_t v){add(k,String(v));};
  num("revision",agenda.revision);
  num("clockOK",time(nullptr)>1700000000);
  num("agendaError",agendaError || !nv);
  out+="\"tasks\":[";
  for(int i=0;i<agenda.count;i++){
    const auto &item=agenda.items[i];
    if(i)out+=",";
    out+="[";out+=String(item.due);out+=",";out+=quote(item.title);
    out+=",";out+=String(int(item.tune));
    out+=",";out+=String(int(item.priority));out+=",";out+=String(int(item.days));
    out+=",";out+=String(int(item.lead));out+="]";
  }
  out+="],\"finished\":[";
  for(int i=0;i<agenda.finished;i++){
    if(i)out+=",";
    out+="[";out+=String(agenda.history[i].at);out+=",";
    out+=quote(agenda.history[i].title);out+="]";
  }
  out+="],";
  add("name",quote(extra.name));num("xp",pet.xp);num("size",life.size);num("palette",pet.palette);
  num("sarcasm",extra.sarcasm);num("sleep",life.sleepStart);num("wake",life.wake);
  num("eco",extra.portable);num("notify",extra.notify);num("goal",extra.goal);
  num("auto",extra.autoCycle);num("cups",cfg.waterGoal);num("water",cfg.reminder);
  for(int i=0;i<3;i++){
    char buf[10];snprintf(buf,sizeof buf,"%02d:%02d",cfg.alarm[i]/60,cfg.alarm[i]%60);
    num("on"+String(i),(cfg.active>>i)&1);add("note"+String(i),quote(extra.notes[i]));add("time"+String(i),quote(buf));
  }
  add("stats",quote(String("Energia ")+pet.energy+" / 100, alegria "+pet.joy+", afinidade "+pet.bond+". "+life.coins+" moedas. Foco "+extra.history[0].focusMin+"/"+extra.goal+" min. Semana "+extra.weekPoints+"/12. Horario favorito "+(extra.favorite()*4)+"h."));
  add("diag",quote(String("BLE ")+phone::progress()+" N"+int(phone::attempts)+" E"+int(phone::stage)+" U"+int(phone::lastStage)+" S"+int(phone::securityCode)+" D"+phone::statusCode()+". RAM livre "+ESP.getFreeHeap()+" B. Flash "+ESP.getFlashChipSize()+" B. Firmware "+ESP.getSketchSize()+" B. Bateria "+(battery.valid?String(battery.mv)+" mV "+(battery.external()?String("tomada"):String(battery.percent())+"%"):String("--"))+". Gravacoes pet "+state.seq+". Tempo ligado "+millis()/1000+" s."));
  String scores;
  for(int i=0;i<8;i++)scores+=String(games[i])+" "+extra.best[i]+". ";
  add("records",quote(scores));num("ota",canOTA());
  out+="\"days\":[";bool first=true;
  for(auto &d:extra.history)if(d.day && d.day+30>extra.history[0].day){
    if(!first)out+=",";first=false;
    out+=String("[")+d.day+","+d.focusMin+","+d.sets+","+d.play+","+d.cups+"]";
  }
  out+="],\"log\":[";first=true;
  for(auto &d:extra.sessions)if(d.sets){
    if(!first)out+=",";first=false;out+=String("[")+d.date+","+d.seconds+","+d.sets+"]";
  }
  out+="]}";reply(200,out);
}
void applyForm(bool routine){
  if(!guard())return;
  if(!routine){
    int a=number("sarcasm",0,100),b=number("sleep",18,23),c=number("wake",0,11),
      d=number("size",0,2),e=number("palette",0,3),k=number("eco",0,1),z=number("notify",0,1);
    String name=clean(http.arg("name"),16);
    if((a|b|c|d|e|k|z)<0 || !name.length()){reply(400,"Dados invalidos");return;}
    extra.sarcasm=a;life.sleepStart=b;life.wake=c;life.size=d;pet.palette=e;extra.portable=k;
    extra.notify=z;life.phaseUntil=0;name.toCharArray(extra.name,sizeof extra.name);
    WiFi.setSleep(k!=0);
  }else{
    int a=number("goal",1,600),b=number("auto",0,1),c=number("cups",1,20),d=number("water",0,4);
    Settings next=cfg;next.active=0;
    if((a|b|c|d)<0){reply(400,"Meta invalida");return;}
    for(int i=0;i<3;i++){
      String t=http.arg("time"+String(i));int h,m;int enabled=number("on"+String(i),0,1);
      if(t.length()!=5 || sscanf(t.c_str(),"%2d:%2d",&h,&m)!=2 || h>23 || h<0 || m>59 || m<0 || enabled<0){
        reply(400,"Horario invalido");return;}
      next.alarm[i]=h*60+m;next.active|=enabled<<i;
    }
    for(int i=0;i<3;i++)clean(http.arg("note"+String(i))).toCharArray(extra.notes[i],21);
    cfg=next;extra.goal=a;extra.autoCycle=b;cfg.waterGoal=c;cfg.reminder=d;assist.changed=true;
    assist.waterAt=millis();assist.delayed&=~8;if(!b)pauseClock=Watch{};
  }
  dirty=moreDirty=true;commit(millis());reply(saveFailed||configError||moreError?500:200,saveFailed||configError||moreError?"Falha na memoria":"Salvo");
}
template<class T> void hexOut(String &s,const T &obj){
  const char *hex="0123456789abcdef";auto b=reinterpret_cast<const uint8_t*>(&obj);
  for(size_t i=0;i<sizeof obj;i++){s+=hex[b[i]>>4];s+=hex[b[i]&15];}
}
template<class T> bool hexIn(const String&s,unsigned&j,T&obj){
  auto b=reinterpret_cast<uint8_t*>(&obj);
  auto val=[](char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};
  for(size_t i=0;i<sizeof obj;i++){int a=val(s[j++]),d=val(s[j++]);if(a<0||d<0)return false;b[i]=a*16+d;}
  return obj.valid();
}
#include "PersonaPanel.h"
void backup(){
  if(!guard())return;
  auto a=state;auto b=cfg;auto c=extra;
  a.crc=a.checksum();if(!b.seq)b.seq=1;b.checksum=b.sum();if(!c.seq)c.seq=1;c.crc=c.sum();
  auto d=persona;d.crc=d.sum();
  String t="ARQ2";t.reserve(3000);hexOut(t,a);hexOut(t,b);hexOut(t,c);hexOut(t,d);reply(200,t);
}
void restore(){
  if(!guard())return;
  String s=http.arg("data");unsigned j=4;Save a;Settings b;Plus c;
  bool extended=s.startsWith("ARQ2");Persona d;
  if((!extended && !s.startsWith("ARQ9")) || s.length()!=4+2*(sizeof a+sizeof b+sizeof c+(extended?sizeof d:0)) ||

    !hexIn(s,j,a)||!hexIn(s,j,b)||!hexIn(s,j,c) || (extended && !hexIn(s,j,d)) || a.life.sleepStart>23 || a.life.wake>11 ||
    a.life.count>8 || a.life.phase>FUN || a.life.affection>3 || c.notify>1 || c.portable>1){
    reply(400,"Backup invalido");return;}
  for(auto code:a.life.log)if(code>RETURNED){reply(400,"Diario invalido");return;}
  assist.edit=0;assist.pending=0;assist.delayed=0;page=FACE;watch=Watch{};focus=Watch{};rest=Watch{};assist.timer=Watch{};pauseClock=Watch{};
  if(extended){d.seq=persona.seq;persona=d;personaDirty=true;}
  a.seq=state.seq;b.seq=cfg.seq;c.seq=extra.seq;state=a;cfg=b;extra=c;
  dirty=assist.changed=moreDirty=true;commit(millis());
  if(!nv||personaError||moreError||configError||saveFailed){reply(500,"Falha na memoria");return;}
  reply(200,"Restaurado. Reiniciando");rebootSoon();
}
void otaChunk(){
  auto &u=http.upload();
  if(u.status==UPLOAD_FILE_START){
    uploaded=false;uploading=false;
    if(!auth()||!otaAt||millis()-otaAt>60000||!canOTA()||!u.filename.endsWith(".bin"))return;
    otaAt=0;commit(millis());uploading=Update.begin(UPDATE_SIZE_UNKNOWN);
  }else if(uploading && u.status==UPLOAD_FILE_WRITE){
    if(Update.write(u.buf,u.currentSize)!=u.currentSize){Update.abort();uploading=false;}
  }else if(uploading && u.status==UPLOAD_FILE_END){uploaded=Update.end(true);uploading=false;}
  else if(uploading && u.status==UPLOAD_FILE_ABORTED){Update.abort();uploading=false;}
}
void changeTask(){
  if(!guard())return;
  if(http.arg("revision")!=String(agenda.revision)){reply(409,"Atualize a lista de tarefas");return;}
  Agenda &next=editAgenda();
  if(http.hasArg("remove")){
    if(!next.resolve(number("remove",0,Agenda::capacity-1),false,0)){
      reply(400,"Tarefa invalida");return;
    }
  }else{
    String title=http.arg("title"),date=http.arg("when");
    title.trim();
    int tune=number("tune",0,2);
    int priority=http.hasArg("priority")?number("priority",0,2):1;
    int days=http.hasArg("days")?number("days",0,127):0;
    int lead=http.hasArg("lead")?number("lead",0,120):0;
    if(priority<0 || days<0 || lead<0){reply(400,"Revise a rotina");return;}
    if(!title.length() || title.length()>40 || clean(title,40)!=title || tune<0){
      reply(400,"Use ate 40 caracteres simples no titulo");return;
    }
    struct tm local={};
    if(!strptime(date.c_str(),"%Y-%m-%dT%H:%M",&local) || local.tm_year<124 || local.tm_year>199){
      reply(400,"Data invalida");return;
    }
    time_t stamp=mktime(&local),now=time(nullptr);
    char check[22];strftime(check,sizeof check,"%Y-%m-%dT%H:%M",&local);
    if(now<1700000000){reply(400,"Ajuste o relogio do pet");return;}
    if(date!=check || stamp<=now){reply(400,"Confira a data e escolha um horario futuro");return;}
    Agenda::Item item{};
    item.due=uint32_t(stamp);item.tune=tune;item.priority=priority;item.days=days;item.lead=lead;
    title.toCharArray(item.title,sizeof item.title);
    if(!next.insert(item)){reply(409,"Limite de 12 tarefas");return;}
  }
  if(!saveAgenda(next)){reply(500,"Erro ao salvar tarefas");return;}
  reply(200,"Agenda atualizada");
}
void setupPortal(){
  snprintf(panelKey,sizeof panelKey,"%05u%05u",unsigned(esp_random()%100000),unsigned(esp_random()%100000));
  snprintf(hotKey,sizeof hotKey,"%05u%05u",unsigned(esp_random()%100000),unsigned(esp_random()%100000));
  http.collectHeaders(fields,1);
  http.on("/",HTTP_GET,[]{lastHttp=millis();http.send_P(200,"text/html; charset=utf-8",html);});
  http.on("/vida",HTTP_POST,personaPanel);
  http.on("/task",HTTP_POST,changeTask);
  http.on("/state",HTTP_POST,statusJson);
  http.on("/pet",HTTP_POST,[]{applyForm(false);});
  http.on("/routine",HTTP_POST,[]{applyForm(true);});
  http.on("/ask",HTTP_POST,[]{
    if(!guard())return;
    String q=http.arg("text");q.trim();
    if(!q.length() || q.length()>320){reply(400,"Pergunta invalida");return;}
    question=q;questionAt=millis();reply(200,"Na fila da ponte local");
  });
  http.on("/question",HTTP_POST,[]{
    if(!guard())return;
    if(millis()-questionAt>120000)question="";
    reply(200,question);question="";
  });
  http.on("/msg",HTTP_POST,[]{
    if(!guard())return;
    clean(http.arg("text"),80).toCharArray(inbox,sizeof inbox);
    if(page!=GAMES && page!=PAIR && page!=PORTAL)page=FACE;
    notice(inbox,SWEET,millis(),18000);reply(200,"Mensagem enviada");
  });
  http.on("/clock",HTTP_POST,[]{
    if(!guard())return;
    struct tm v={};String s=http.arg("date");
    if(!strptime(s.c_str(),"%Y-%m-%dT%H:%M",&v)||v.tm_year<124||v.tm_year>190){reply(400,"Data invalida");return;}
    time_t t=mktime(&v);char tmp[22];strftime(tmp,sizeof tmp,"%Y-%m-%dT%H:%M",&v);
    if(s!=tmp){reply(400,"Confira a data");return;}
    timeval tv={t,0};settimeofday(&tv,nullptr);reply(200,"Horario ajustado");
  });
  http.on("/net",HTTP_POST,[]{
    if(!guard())return;
    String id=http.arg("ssid"),pw=http.arg("pass");
    if(!id.length() || id.length()>32 || pw.length()<8 || pw.length()>63 || id.indexOf('\n')>=0){reply(400,"Rede invalida");return;}
    if(!memory.putString("network",id+"\n"+pw)){reply(500,"Falha ao salvar");return;}
    commit(millis());reply(200,"Rede salva. Reiniciando");rebootSoon();
  });
  http.on("/backup",HTTP_POST,backup);http.on("/restore",HTTP_POST,restore);
  http.on("/update",HTTP_POST,[]{
    if(!guard())return;
    if(uploaded){uploaded=false;reply(200,"Atualizado");rebootSoon();}
    else reply(400,"OTA bloqueada ou imagem rejeitada");
  },otaChunk);
}
void openAp(){
  WiFi.mode(WIFI_AP_STA);ap=WiFi.softAP("Arquedy-Config",hotKey);apSince=millis();
}
// Redes candidatas. No S3 as do Private.h (ARQ_SSID e ARQ_SSID2) vêm primeiro e a rede salva
// pelo painel fica de reserva. As strings ficam aqui porque NetList guarda só ponteiros.
NetList nets;
String savedId,savedPass;
Tick joinAt=0;
void joinNet(){
  WiFi.begin(nets.id[nets.pick],nets.pass[nets.pick]);
  joinAt=millis();
}
void networkBegin(){
  netNap=ntpDone=false;gotNtp=false;
  esp_sntp_set_time_sync_notification_cb(timeReceived);
  radioOnly=false;onlineMode=true;WiFi.persistent(false);WiFi.mode(WIFI_STA);
  WiFi.setSleep(extra.portable);WiFi.setAutoReconnect(true);
  // Volta a tentar primeiro a última rede escolhida (útil no Portátil, que religa o Wi-Fi).
  const int last=nets.pick;
  nets=NetList{};
#if ARQ_TOUCH
  nets.add(ARQ_SSID,ARQ_PASSWORD);
  nets.add(ARQ_SSID2,ARQ_PASSWORD2);
#endif
  String net=memory.getString("network","");int i=net.indexOf('\n');
  if(i>0){
    savedId=net.substring(0,i);savedPass=net.substring(i+1);
    // Only correct the old private default. Preserve custom networks.
    if(savedId==ARQ_SSID && savedPass+","==ARQ_PASSWORD)savedPass=ARQ_PASSWORD;
    nets.add(savedId.c_str(),savedPass.c_str());
  }
  nets.add(ARQ_SSID,ARQ_PASSWORD);
  nets.add(ARQ_SSID2,ARQ_PASSWORD2);
  if(!nets.count){openAp();return;}
  if(last<nets.count)nets.pick=last;
  joinNet();
}
// Rede fora do ar: depois de 15 s sem conexão tenta a outra, alternando.
void netRetry(Tick n){
  if(!onlineMode || ap || !nets.count)return;
  if(WiFi.status()==WL_CONNECTED)joinAt=n;
  else if(nets.shouldSwitch(false,n-joinAt)){WiFi.disconnect();nets.next();joinNet();}
}
void networkTick(Tick n){
  if(restartAt && n-restartAt>=1200){ESP.restart();return;}
  if(question.length() && n-questionAt>120000)question="";
  if(ap && n-apSince>=600000 && !uploading){WiFi.softAPdisconnect(true);ap=false;}
  bool active=onlineMode && (ap || WiFi.status()==WL_CONNECTED);
  netRetry(n);
  if(active && !webRunning){http.begin();webRunning=true;}
  if(!active && webRunning){http.stop();webRunning=false;}
  if(webRunning)http.handleClient();
  n=millis();
  if(!active || ap)gotNtp=false;
  if(gotNtp.exchange(false) && active && !ap && !ntpDone){ntpAt=n;ntpDone=true;}
  if(netNap && (!extra.portable || n-offlineAt>=21600000UL)){networkBegin();return;}
  if(!fetchBusy && extra.portable && onlineMode && ntpDone && !ap && !busyWeb(n) && page!=PORTAL &&
     n-ntpAt>=60000 && (!lastHttp || n-lastHttp>=120000) && !question.length()){
    stopNet();netNap=true;offlineAt=n;
  }
}
void panelAction(Event e,Tick n){
  if(fetchBusy && (e==RESET || e==B)){notice("Aguarde a consulta",DRY,n);return;}
  if(e==B){
    if(!onlineMode)networkBegin();
    else if(!wifi && !ap)openAp();
    else if(!busyWeb(n)){stopNet();netNap=false;}
  }
  if(e==RESET && canOTA()){otaAt=n;notice("OTA aberta 60 s",DRY,n);}
  if(e==A)page=MENU;
}
void panelDraw(Tick n){
  String ip=ap?WiFi.softAPIP().toString():WiFi.localIP().toString();
  textLine(ap?"Arquedy-Config":wifi?"http://":netNap?"WiFi em repouso":onlineMode?"Sem conexao":"WiFi desligado",25,muted);
  if(!ap && !wifi){
    if(netNap){textLine("Hora sincronizada",52,cyan);textLine("Retorno em ate 6h",74);}
    else if(onlineMode){textLine("Tentando conectar",48);textLine("Confira o WiFi 2.4G",66,gold);}
  }
  if(ap||wifi){
    textLine(ip.c_str(),38,cyan);
    textLine("Codigo do painel",53,muted);textLine(panelKey,65,white,2);
    if(ap)textLine((String("WiFi ")+hotKey).c_str(),88,gold);
    else textLine(otaAt && n-otaAt<60000?"OTA autorizada":canOTA()?"Segure 3s para OTA":"Atualize por USB",89,muted);
  }
  textLine(!onlineMode?"Ligar WiFi":!wifi&&!ap?"Criar rede":"Parar WiFi",109);
}
#else
void panelAction(Event,Tick){}
void panelDraw(Tick){}
#endif

