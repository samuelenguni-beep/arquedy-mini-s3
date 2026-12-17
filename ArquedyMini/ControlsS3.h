#pragma once
// Included inside ui after the screen and application state declarations.
int sceneId(){
  return phone::pin>=0?1000+int(phone::pin):clearing?200:assist.pending?300+assist.first():taskDue?400+int(agenda.revision%500):int(page);
}
void controls(bool invalidate=false){
  int scene=sceneId();
  if(scene==FACE)scene=100+tab;
  int active=finger.down && !finger.ignore && finger.x>=240?finger.y/60:-1;
  static int oldScene=-1,oldActive=-1;
  if(invalidate)oldScene=-1;
  if(scene==oldScene && active==oldActive)return;
  const char *a="A",*b="B";
  if(phone::pin>=0 || clearing){a="Nao";b="Sim";}
  else if(assist.pending){a="Adiar";b="Sair";}
  else if(taskDue){a="Adiar";b="Feito";}
  else if(page==DISPLAY_PREFS){a="Prox";b="Mudar";}
  else if(page==TASK_LIST){a="Prox";b="Som";}
  else if(page==FACE){a="Abas";b=tab==PET_TAB?"Afeto":"Abrir";}
  else if(page==MENU){a="Prox";b="Abrir";}
  else if(page==COLORS){a="Mudar";b="Salvar";}
  const char *labels[]={a,b,"Inicio","Cores"};
  lcd.setTextWrap(false);lcd.setTextSize(2);
  for(int i=0;i<4;i++){
    if(scene==oldScene && i!=active && i!=oldActive)continue;
    uint16_t bg=i==active?0x07ff:i<2?0x1149:0x10c4;
    lcd.fillRoundRect(242,60*i+2,76,56,9,bg);
    lcd.setTextColor(i==active?0:0xffff);
    lcd.setCursor(280-6*strlen(labels[i]),22+i*60);lcd.print(labels[i]);
  }
  oldScene=scene;oldActive=active;
}
Event readFinger(Tick n){
  static Tick poll=0;
  if(n-poll<10)return NONE;
  poll=n;
  int x=0,y=0;
  auto result=point(x,y);
  if(result==ft6336::ERROR || result==ft6336::CANCEL){
    // A failed transaction or second finger must never confirm a long press.
    finger.ignore=true;finger.down=false;keys.b.down=false;
    if(!touchOK){finger.wake(millis());light(finger.light);}
    return NONE;
  }
  bool pressed=result==ft6336::DOWN;
  int scene=sceneId();
  auto cmd=finger.sample(pressed,x,y,n,scene,scene==MENU,scene==FACE);
  int target=finger.light;
  if(finger.automatic && target && !pressed && n-finger.last>=60000 && finger.timeout>=120)
    target=(finger.pwm()+1)/2;
  if(life.sleeping(hour) && target>50 && scene!=DISPLAY_PREFS)target=50;
  if(finger.automatic && !pressed && !finger.down && finger.light && n-finger.last+1000>=Tick(finger.timeout)*1000){
    Tick remaining=Tick(finger.timeout)*1000-(n-finger.last);
    target=1+(target-1)*remaining/1000;
  }else if(target && applied>target+3 && !pressed)target=applied-3;
  light(target);
  if(!finger.light)rgb(0);
  if(pressed){
    if(n-lastInput>3600000 && scene==FACE)missed=true;
    static Tick observedAt=0;
    if(hour>=0 && (!observedAt || n-observedAt>=900000)){
      extra.observe(hour);moreDirty=true;observedAt=n;
    }
    lastInput=n;
  }
  keys.b.down=finger.down && !finger.ignore &&
    (finger.x>=240?(finger.y>=60 && finger.y<120):(scene==FACE || (scene!=MENU && finger.x>=120)));
  keys.b.since=finger.start;
  if(surfaceInput(scene,cmd,pressed,x,n))return NONE;
  using F=Finger;
  switch(cmd){
    case F::LEFT:case F::NEXT:return A;
    case F::RIGHT:return B;
    case F::LONG_B:return HOLD;
    case F::LONGER_B:return RESET;
    case F::HOME:return BACK;
    case F::PALETTE:return BOTH;
    case F::PREV:
      selected=selected==CLOCK?COUNT-1:selected-1;
      return NONE;
    case F::ROW:
      selected=CLOCK+(selected-CLOCK+finger.rowOffset()+COUNT-CLOCK)%(COUNT-CLOCK);
      return B;
    case F::TAB:
      tab=finger.tabIndex();duration=0;
      return tab==MENU_TAB?B:NONE;
    case F::SWIPE_LEFT:return A;
    case F::SWIPE_RIGHT:tab=(tab+3)%4;duration=0;return NONE;
    default:return NONE;
  }
}
