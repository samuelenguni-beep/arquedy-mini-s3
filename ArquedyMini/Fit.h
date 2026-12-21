#pragma once
// Included inside ui. Only the UI task touches the queue and the cached plan.
// S3: telas RITMO (painel e vínculo) e RITMO_TREINO (ficha). Os comandos ficam na barra
// lateral (ControlsS3.h); o texto da tela não repete os botões.
namespace fit {
#include "FitWire.h"
#include "FitStore.h"
Outbox box;
Plan plan;
bool pairing=false,urgent=false,failed=false,blocked=false,sending=false;
char pin[7]={},request[160],url[240],response[3586];
int edit=0,slide=0;
Tick attempt=0,remaining=0,previousTick=0,startedPair=0,changedSlide=0;
uint32_t waterDay=0;
bool paused=false;
// adjusted: carga ou quantidade da primeira série mudou no Mini e ainda não foi confirmada.
bool adjusted=false;
// silent: a fila parou por falta de resposta (rede, gateway ou Ritmo), não por conflito.
bool silent=false;
int strikes=0;
constexpr int MAX_STRIKES=8; // cerca de 6 min com Wi-Fi, uma tentativa a cada 45 s
// Última ação no Treino Ritmo, fim de descanso ou sessão recebida. 0 = nenhuma.
Tick activeAt=0;
constexpr Tick NIGHT_GUARD=600000;
// Gravação na flash: séries tiradas da ficha desde a última gravação dela, confirmações da
// fila ainda não gravadas e quando a ficha foi gravada inteira pela última vez.
Cursor cursor;
int unsaved=0;
Tick planSavedAt=0;
uint32_t today(){return (time(nullptr)+UTC_OFFSET)/86400;}
// Última gravação do Fit na NVS falhou (fila ou ficha). Aparece como Erro NVS em Sistema.
bool storeError=false;
bool save(){
  if(nv && saveQueue(memory,box)){unsaved=0;storeError=false;return true;}
  storeError=true;notice("Erro memoria Fit",SAD,millis());return false;
}
void begin(){
  if(!nv)return;
  // Fila de tamanho fixo das versões anteriores (2,1 KB mesmo vazia): regrava só o usado.
  if(loadQueue(memory,box)==WIDE)save();
  // Formato antigo da ficha (linhas de 64 bytes): sai da NVS; a próxima sincronização baixa de novo.
  if(memory.getBytesLength("fitP1"))memory.remove("fitP1");
  if(box.linked){
    const bool wide=memory.getBytesLength(PLAN_KEY)==sizeof(Plan);
    // Ficha de tamanho fixo (2,7 KB): regrava compacta, já sem as séries do cursor.
    if(loadPlan(memory,plan,cursor)&&wide&&plan.count<48&&!savePlan(memory,plan,cursor))storeError=true;
  }
  waterDay=cfg.day;
}
void randomHex(char *out,int words){
  for(int i=0;i<words;i++)snprintf(out+i*8,9,"%08lx",(unsigned long)esp_random());
}
bool enqueue(EventRow row){
  if(box.count>=64 || blocked){notice("Confira fila Fit",DRY,millis());return false;}
  if(time(nullptr)<1700000000){notice("Acerte o relogio",DRY,millis());return false;}
  row.stamp=time(nullptr);
  box.rows[box.count++]=row;
  if(!save()){box.count--;return false;}
  urgent=true;return true;
}
void drink(bool undo,Tick n){
  EventRow item={};
  char cup[17];strcpy(cup,box.lastCup);
  const uint32_t day=box.cupDay;
  if(undo){
    if(!box.lastCup[0]||box.cupDay!=today()){notice("Sem copo do Mini",DRY,n);return;}
    strcpy(item.id,box.lastCup);item.kind='u';box.lastCup[0]=0;
  }else{randomHex(item.id,2);item.kind='w';strcpy(box.lastCup,item.id);box.cupDay=today();}
  // Uma gravação só: o copo entra na fila já com o último copo do dia atualizado.
  if(!enqueue(item)){strcpy(box.lastCup,cup);box.cupDay=day;return;}
  if(undo){if(plan.water>=250)plan.water-=250;}
  else{plan.water+=250;assist.drink(n);}
  cfg.cups=min(100,plan.water/250);assist.changed=true;
  notice(undo?"-250 ml":plan.water>=plan.goal?"Meta atingida!":"+250 ml",HAPPY,n);
}
void wake(){
#if defined(ARQ_API_URL) && defined(ARQ_API_TOKEN)
  if(!onlineMode)networkBegin();
  if(!box.linked){
    if(!box.token[0]){randomHex(box.token,8);if(!save()){box.token[0]=0;return;}}
    pairing=true;startedPair=millis();
  }
  urgent=true;
#else
  notice("Configure a API",DRY,millis());
#endif
}
bool prepare(Tick n){
#if defined(ARQ_API_URL) && defined(ARQ_API_TOKEN)
  if(blocked||(!box.count&&edit)||(!pairing&&!box.linked))return false;
  if(!urgent&&attempt &&n-attempt<(failed?45000u:pairing?6000u:page==RITMO_TREINO||page==RITMO||page==WATER?15000u:extra.portable?300000u:60000u))return false;
  const char *base=ARQ_API_URL,*path=strstr(base,"/v1/resumo");
  if(!path||strncmp(base,"https://",8)||path-base>205)return false;
  snprintf(url,sizeof url,"%.*s/v1/ritmo/sincronizar",int(path-base),base);
  sending=box.count!=0;
  if(sending){
    auto &r=box.rows[0];
    snprintf(request,sizeof request,"%s|%s|%s|%lu|%u|%lu|%d",box.token,r.kind=='s'?"set":r.kind=='w'?"drink":"undo",r.id,(unsigned long)r.grams,unsigned(r.qty),(unsigned long)r.stamp,box.generation);
  }else snprintf(request,sizeof request,"%s|%s",box.token,pairing?"pair":"sync");
  attempt=n;urgent=false;return true;
#else
  return false;
#endif
}
// Envio da fila sem resposta válida. Depois de várias seguidas a fila para e libera o descarte.
void strike(Tick n){
  if(++strikes<MAX_STRIKES)return;
  blocked=silent=true;strikes=0;notice("Fila sem resposta",DRY,n);
}
void accept(bool ok,Tick n){
  failed=true;
  // Sem resposta: grava as confirmações pendentes antes de o Mini poder dormir sem rede.
  if(!ok){if(unsaved)save();if(sending)strike(n);return;}
  if(!strcmp(response,"revoked")){
    if(box.count){blocked=true;notice("Vinculo revogado",DRY,n);return;}
    box=Outbox{};plan=Plan{};save();memory.remove(PLAN_KEY);memory.remove(CURSOR_KEY);cursor=Cursor{};
    remaining=0;edit=0;pin[0]=0;notice("Desvinculado",DRY,n);return;
  }
  if(sending){
    if(!strcmp(response,"different")||!strcmp(response,"closed")||!strcmp(response,"invalid")){
      blocked=true;notice("Revisar fila Fit",DRY,n);return;
    }
    if(strcmp(response,"ok")&&strcmp(response,"record")&&strcmp(response,"cardio")){strike(n);return;}
    strikes=0;
    if(!strcmp(response,"record"))notice("Novo recorde!",STAR,n);
    if(!strcmp(response,"cardio"))notice("Cardio feito!",PROUD,n);
    memmove(box.rows,box.rows+1,(--box.count)*sizeof(EventRow));
    if(ackSaveDue(box.count,unsaved))save();
    urgent=true;failed=false;return;
  }
  if(!box.linked&&!pairing)return;
  if(pairing&&strlen(response)==10&&!strncmp(response,"pin|",4)){
    strcpy(pin,response+4);failed=false;return;
  }
  if(box.count||edit){urgent=true;return;}
  Plan *p=new(std::nothrow) Plan();
  int generation=0;
  if(!p||!parse(response,*p,generation)){delete p;return;}
  // Mantém o ajuste feito no Mini enquanto a mesma série segue em primeiro na ficha.
  if(adjusted&&plan.count&&p->count&&!strcmp(plan.session,p->session)&&!strcmp(plan.row[0].id,p->row[0].id)){
    p->row[0].qty=plan.row[0].qty;p->row[0].grams=plan.row[0].grams;
  }else adjusted=false;
  if(strcmp(plan.session,p->session)){remaining=0;paused=false;}
  bool start=strcmp(plan.session,p->session)&&p->count;
  if(start){lastInput=n;activeAt=n;edit=0;}
  if(p->level>plan.level)notice("Subi de nivel!",STAR,n);
  else if(p->total>plan.total)notice("Orgulho de voce!",PROUD,n);
  else if(start)notice("Bora treinar!",FOCUSED,n);
  else if(p->water>=p->goal&&plan.water<plan.goal)notice("Meta de agua!",HAPPY,n);
  if(start&&page==FACE&&!taskDue&&!assist.pending&&phone::pin<0&&!life.sleeping(hour))page=RITMO_TREINO;
  // Séries mudaram: grava já. Só números do painel: no máximo a cada 30 min.
  const bool rows=rowsChanged(plan,*p),panel=memcmp(&plan,p,sizeof plan);
  plan=*p;
  if(rows||(panel&&(!planSavedAt||n-planSavedAt>=PANEL_SAVE_MS))){
    if(savePlan(memory,plan,cursor))planSavedAt=n;
    else{storeError=true;notice("Ficha so na RAM",DRY,n);}
  }
  delete p;
  waterDay=today();
  cfg.cups=min(100,plan.water/250);cfg.waterGoal=min(24,(plan.goal+249)/250);
  if(plan.water>=plan.goal){assist.pending&=~8;assist.delayed&=~8;}
  if(!box.linked||generation!=box.generation){box.linked=true;box.generation=generation;save();}
  pairing=false;pin[0]=0;failed=false;
}
void tick(Tick n){
  if(pairing&&n-startedPair>=300000){pairing=false;pin[0]=0;}
  if(box.linked&&time(nullptr)>1700000000&&today()>waterDay){
    if(waterDay)plan.water=0;
    waterDay=today();urgent=true;
  }
  if(page==RITMO&&box.linked&&!blocked&&!extra.portable&&n-changedSlide>12000){
    slide=(slide+1)%5;changedSlide=n;
  }
  if(remaining&&!paused){
    Tick dt=n-previousTick;
    if(dt>=remaining){remaining=0;activeAt=n;bell("Fim do descanso",n);}
    else remaining-=dt;
  }
  previousTick=n;
}
// A hibernação noturna espera o descanso, o pareamento, 10 min após a última ação do treino
// e a fila enquanto ela está sendo enviada. Fila sem rede ou em conflito não impede o sono.
bool holdNight(Tick n){
  if((remaining&&!paused)||pairing)return true;
  if(activeAt&&n-activeAt<NIGHT_GUARD)return true;
  return box.count&&wifi&&!failed&&!blocked;
}
void action(Event e,Tick n){
  // No S3 a fila parada também é tratada no Treino Ritmo (a tela mostra Tentar e Descartar).
  if(page==RITMO||blocked){
    if(e==A){slide=(slide+1)%5;changedSlide=n;}
    // B tenta a fila de novo. Um conflito real volta a parar na primeira resposta.
    if(e==B){if(blocked){blocked=silent=false;strikes=0;}wake();}
    if(e==RESET&&blocked&&box.count){
      memmove(box.rows,box.rows+1,(--box.count)*sizeof(EventRow));
      save();blocked=silent=false;strikes=0;urgent=true;notice("Evento descartado",DRY,n);
    }
    return;
  }
  activeAt=n;
  if(blocked)return;
  if(!box.linked||!plan.count){if(e==B)wake();return;}
  Row &r=plan.row[0];
  if(e==HOLD){edit=(edit+1)%(r.cardio?2:3);return;}
  if(edit){
    int delta=e==A?-1:e==B?1:0;
    const int qty=r.qty,grams=r.grams;
    if(edit==1)r.qty=constrain(r.qty+delta,1,r.cardio?300:100);
    else r.grams=constrain(r.grams+delta*500,0,1000000);
    if(r.qty!=qty||r.grams!=grams)adjusted=true;
    return;
  }
  if(e==B){if(remaining)paused=!paused;else wake();return;}
  if(e!=A||remaining)return;
  if(!r.qty){notice("Ajuste a quantidade",DRY,n);return;}
  EventRow item={};strcpy(item.id,r.id);item.kind='s';item.grams=r.grams;item.qty=r.qty;
  if(!enqueue(item))return;
  adjusted=false;
  remaining=plan.left>1?r.rest*1000u:0;paused=false;previousTick=n;
  consume(memory,plan,cursor);
  notice(extra.sarcasm>=60?"Mais uma, fera!":"Boa serie!",PROUD,n);
}
void draw(Tick n){
  char b[64];
  if(blocked){
    textLine(silent?"Fila sem resposta":"Conflito na fila",26,gold);
    auto &r=box.rows[0];
    snprintf(b,sizeof b,"%c %u / %.1f kg",r.kind,unsigned(r.qty),r.grams/1000.0);textLine(b,45);
    textLine("Confira no Ritmo",64);textLine("Tentar envia de novo",85);textLine("Segure 3s: descarta 1",100,gold);return;
  }
  if(!box.linked){
    textLine("Perfil > Arquedy",30);
    textLine(pin[0]?pin:"------",51,gold,2);
    textLine(failed?"Falha na API":pairing?"Aguardando...":"Toque em Gerar codigo",89,cyan);
    textLine("Codigo vale 5 min",108,muted);return;
  }
  snprintf(b,sizeof b,"%s  Fila %u",failed||!wifi?"Offline":"WiFi",box.count);textLine(b,114,muted);
  if(page==RITMO_TREINO){
    if(!plan.count){textLine(plan.left? "Baixe o proximo lote":plan.session[0]=='-'?"Inicie pelo Ritmo":"Feche pelo Ritmo",43);textLine("Toque em Sincronizar",85,cyan);return;}
    auto &r=plan.row[0];textLine(r.name,25,cyan);
    snprintf(b,sizeof b,"Serie %d/%d",r.set,r.total);textLine(b,40);
    if(r.cardio)snprintf(b,sizeof b,"%d min",r.qty);
    else snprintf(b,sizeof b,"%.2f kg x %d",r.grams/1000.0,r.qty);
    textLine(b,55,edit?gold:white);
    if(edit){textLine(edit==2?"Ajustando a carga":"Ajustando a qtd",74,gold);textLine("Segure 1s: avanca",94);}
    else if(remaining){snprintf(b,sizeof b,"%s %lus",paused?"Pausa":"Descanso",(unsigned long)((remaining+999)/1000));textLine(b,76,gold);}
    else{textLine("Confira e confirme",74,cyan);textLine("Segure 1s: ajustar",94);}
    if(!edit&&plan.count>1&&remaining&&plan.row[1].set==1&&n%5000<2000){
      g.fillRect(0,90,128,15,0);snprintf(b,sizeof b,"Prox %.14s",plan.row[1].name);textLine(b,94,cyan);
    }
    return;
  }
  if(slide==0){
    snprintf(b,sizeof b,"Nivel %d / 10",plan.level);textLine(b,27,gold);
    // Mascot and accessories grow with the number of completed workouts.
    int size=9+plan.level;
    g.fillCircle(64,61,size,cyan);
    g.fillCircle(59,60,2,0);g.fillCircle(69,60,2,0);
    if(plan.level>=2)g.fillRoundRect(62-size,51,2*size+4,4,2,gold);
    if(plan.level>=4)for(int x:{32,96}){g.fillRect(x-8,60,16,3,white);for(int d:{-8,6})g.fillRect(x+d,53,4,17,gold);}
    if(plan.level>=7)g.fillCircle(64,76,5,gold);
    if(plan.level==10)for(int x:{56,64,72})g.fillTriangle(x-4,49,x,40,x+4,49,gold);
    snprintf(b,sizeof b,"%d treinos",plan.total);textLine(b,84);
  }else if(slide==1){
    snprintf(b,sizeof b,"Semana %d/%d",plan.week,plan.days);textLine(b,34,cyan);
    snprintf(b,sizeof b,"Cardio %d min",plan.minutes);textLine(b,55);
    snprintf(b,sizeof b,"%d/%d ml",plan.water,plan.goal);textLine(b,77,gold);
  }else if(slide==2){
    snprintf(b,sizeof b,"Peso %.1f kg",plan.kg/10.0);textLine(b,32);
    snprintf(b,sizeof b,"Variacao %+.1f",(plan.kg-plan.first)/10.0);textLine(b,52);
    snprintf(b,sizeof b,"Meta %.1f kg",plan.target/10.0);textLine(plan.target?b:"Meta nao definida",73,cyan);
  }else{
    textLine("Avaliacao do Ritmo",25,cyan);
    if(plan.message[0]=='-')textLine("Sem resumo recente",52);
    else for(int i=0;i<5;i++){
      int pos=(slide-3)*90+i*18;if(pos>=int(strlen(plan.message)))break;
      snprintf(b,sizeof b,"%.18s",plan.message+pos);textLine(b,39+i*11);
    }
  }
  snprintf(b,sizeof b,"%d / 5",slide+1);textLine(b,99,muted);
}
}
