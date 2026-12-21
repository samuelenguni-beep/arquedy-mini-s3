#pragma once
void accent(int id){
  unsigned level=1+pet.xp/100;
  if(level>=10)for(int i=-1;i<2;i+=2)g.fillCircle(64+40*i,45,2,0x7dff);
  if(level>=15)for(int i=-1;i<2;i+=2)g.drawLine(64+37*i,63,64+41*i,59,gold);
  if(level>=20)for(int i=-1;i<2;i+=2)g.drawLine(64+37*i,67,64+41*i,64,gold);
  if(level>=30)for(int i=-1;i<2;i+=2)g.fillCircle(64+32*i,26,2,pink);
  if(level>=40)for(int i=-1;i<2;i+=2)g.drawLine(64+35*i,26,64+39*i,22,cyan);
  if(level>=50)for(int i=-1;i<2;i+=2)g.fillTriangle(64+i*37,18,64+i*41,23,64+i*45,18,gold);

  if(id==1){
    for(int i=-1;i<=1;i+=2){g.fillCircle(64+5*i,63,3,gold);g.fillTriangle(64+6*i,60,64+16*i,60,64+7*i,66,gold);}
  }
  if(id==2){
    for(int k=-2;k<=2;k++)g.fillCircle(64+k*6,22+k*k,3,k%2?pink:gold);
  }
  if(id==3){
    for(int i=-1;i<=1;i+=2){
      g.fillTriangle(64,18,70,25,58,25,cyan);g.fillTriangle(64,31,70,25,58,25,0x6cff);
      g.fillCircle(64+i*40,67,2,white);
    }
  }
}
void gameDraw(Tick n){
  char b[32];int j=game.id;
  textLine(games[j],7,cyan);
  if(game.phase==Arcade::PICK){
    snprintf(b,sizeof b,"%d / 10",j+1);textLine(b,28,muted);
    textLine(hints[j],49);if(j<8)snprintf(b,sizeof b,"Recorde %d",extra.best[j]);else strcpy(b,"8 rodadas");textLine(b,71,gold);
    textLine("Escolha e jogue",100,cyan);return;
  }
  if(game.phase==Arcade::RESULT){
    textLine(game.won?"Mandou bem!":"Quase...",75,gold);
    eyes(game.won?HAPPY:SAD,n);
    snprintf(b,sizeof b,"%s %d",game.record?"Recorde":"Pontos",game.score);
    textLine(b,89);textLine(gotPrize?"+10 XP  +2 moedas":game.won?"Boa partida":"Mais uma?",102,cyan);
    textLine("Jogar novamente?",116,muted);return;
  }
  textLine(hints[j],23,muted);
  switch(j){
    case 0:
      if(n-game.start>=game.wait){g.fillRoundRect(20,42,88,49,10,cyan);textLine("Toque!",57,0,2);}
      else textLine("Espere...",55);break;
    case 1:{
      int cue=game.cue(n);
      if(cue!=2)textLine(cue<0?"Sua vez":cue?"Direita":"Esquerda",51,cyan,2);
      snprintf(b,sizeof b,"%d / %d",game.choice,game.round);textLine(b,92);break;}
    case 2:
      g.drawFastVLine(64,40,67,muted);
      g.fillRoundRect(19+game.y*64,39+int((n-game.last)*51/game.wait),25,12,4,0xfb03);
      g.fillRoundRect(19+game.x*64,91,25,12,4,cyan);break;
    case 3:{
      const char *moves[]={"Pedra","Papel","Tesoura"};
      textLine(moves[game.choice],45,white,2);
      if(game.round){snprintf(b,sizeof b,"Pet: %s",moves[game.y]);textLine(b,73,muted);}
      snprintf(b,sizeof b,"%d x %d",game.score,game.z);textLine(b,94,gold);break;}
    case 4:case 5:
      g.fillRect(14,57,100,12,0x2104);g.fillRect(j==4?51:22,57,j==4?27:85,12,0x046c);
      g.fillCircle(14+(j==4?game.fish(n):game.x),63,4,white);
      snprintf(b,sizeof b,"%d / %d",j==4?game.round:game.score,j==4?3:120);textLine(b,88);break;
    case 6:
      textLine(game.round%2?"Direita":"Esquerda",44,cyan,2);
      g.fillRect(14,84,100,6,0x2104);g.fillRect(14,84,game.round*100/24,6,cyan);break;
    case 8:case 9:
      if(j==8)snprintf(b,sizeof b,"%d",game.x);
      else snprintf(b,sizeof b,"%d  %d",game.x,game.y);
      textLine(b,45,white,2);
      g.fillRect(14,89,100-int((n-game.last)/30),5,gold);break;
    case 7:
      snprintf(b,sizeof b,"%d+%d=%d",game.x,game.y,game.z);textLine(b,53,white,2);
      g.fillRect(14,89,100-int((n-game.last)/45),5,gold);break;
  }
  if(j==2 || j>=7){snprintf(b,sizeof b,"Pontos %d",game.score);textLine(b,111,cyan);}
}

