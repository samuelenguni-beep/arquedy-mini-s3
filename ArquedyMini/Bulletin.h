#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
namespace feeds {
enum Source {WEATHER,NEXT,RESULTS,NEWS,TOTAL};
struct Card { char title[122]={},detail[190]={}; };
struct Batch {
  Card list[4];
  int count=0;
  bool rain=false;
};
inline void plain(char* dst,size_t cap,const char* src){
  size_t j=0;
  while(*src && j+1<cap){
    unsigned char c=*src++;
    if(c=='<'){
      if(!strncmp(src,"![CDATA[",8)){src+=8;continue;}
      while(*src && *src!='>')src++;
      if(*src)src++;
      c=' ';
    }else if(c==']' && !strncmp(src,"]>",2)){src+=2;continue;}
    else if(c=='&'){
      if(!strncmp(src,"amp;",4)){src+=4;c='&';}
      else if(!strncmp(src,"quot;",5)){src+=5;c='"';}
      else if(!strncmp(src,"apos;",5)){src+=5;c='\'';}
      else if(!strncmp(src,"#39;",4)){src+=4;c='\'';}
    }else if(c==195 && *src){
      unsigned char accent=*src++;int k=accent & 31;
      c="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPS"[k];if(accent>=160 && c>=65 && c<=90)c+=32;
    }else if(c>=128){while((*src&192)==128)src++;c=' ';}
    if(c<=32){if(!j || dst[j-1]==' ')continue;c=' ';}
    dst[j++]=char(c);
  }
  if(*src && j>3)memcpy(dst+j-3,"...",3);
  dst[j]=0;
}
struct Rss {
  char tag[48]={},body[620]={};
  int t=0,b=0,field=0;
  bool inside=false,item=false;
  void push(char c,Batch& out){
    if(out.count>=4)return;
    if(c=='<'){inside=true;t=0;return;}
    if(!inside){if(field && b<619)body[b++]=c;return;}
    if(c!='>'){
      if(t<47)tag[t++]=c;
      if(t==8 && !memcmp(tag,"![CDATA[",8))inside=false;
      return;
    }
    tag[t]=0;inside=false;
    if(!strcmp(tag,"item")){item=true;field=0;out.list[out.count]=Card{};}
    if(!item)return;
    Card& v=out.list[out.count];
    if(!strcmp(tag,"title")){field=1;b=0;}
    if(!strcmp(tag,"atom:subtitle") || (!strcmp(tag,"description") && !v.detail[0])){field=2;b=0;}
    if((field==1 && !strcmp(tag,"/title")) || (field==2 &&
        (!strcmp(tag,"/atom:subtitle") || !strcmp(tag,"/description")))){
      body[b]=0;
      if(field==1)plain(v.title,sizeof v.title,body);else plain(v.detail,sizeof v.detail,body);
      field=0;
    }
    if(!strcmp(tag,"/item")){if(v.title[0])out.count++;item=false;field=0;}
  }
};
struct Forecast {
  float temp=-100,later[6]={},mm[6]={};
  int code=-1,chance[6]={},nt=0,nm=0,np=0;
  char hours[6][6]={};int nh=0;
  void value(const char* parent,const char* key,const char* v){
    char *end=nullptr;
    double num=strtod(v,&end);
    if(!strcmp(parent,"time") && strlen(v)>=16 && v[10]=='T' && nh<6){
      memcpy(hours[nh++],v+11,5);return;
    }
    if(end==v || *end || !(num>=-100 && num<=1000))return;
    if(!strcmp(parent,"current")){
      if(!strcmp(key,"temperature_2m"))temp=num;
      if(!strcmp(key,"weather_code"))code=int(num);
    }
    if(!strcmp(parent,"temperature_2m") && nt<6)later[nt++]=num;
    if(!strcmp(parent,"precipitation") && nm<6)mm[nm++]=num;
    if(!strcmp(parent,"precipitation_probability") && np<6)chance[np++]=int(num);
  }
  void finish(Batch& out){
    if(code<0 || temp<=-100 || nt!=6 || nm!=6 || np!=6 || nh!=6)return;
    const char* sky=code==0?"Ceu limpo":code<=2?"Sol e nuvens":code==3?"Nublado":
      code<=48?"Nevoeiro":code<=57?"Garoa":code>=95?"Trovoada":"Chuva";
    out.rain=chance[1]>=60 || mm[1]>=0.2f;
    auto &v=out.list[0];
    snprintf(v.title,sizeof v.title,"%.1f C  %s",temp,sky);
    snprintf(v.detail,sizeof v.detail,"Ate %s: %d%%  %.1fmm",hours[1],chance[1],mm[1]);
    for(int i=1;i<4;i++){
      int k=i*2-1;
      auto &h=out.list[i];
      snprintf(h.title,sizeof h.title,"%s   %.1f C",hours[k],later[k]);
      snprintf(h.detail,sizeof h.detail,"Chuva %d%%  %.1fmm",chance[k],mm[k]);
    }
    out.count=4;
  }
};
struct Match {
  char date[32]={},team[2][12]={},score[2][6]={},state[8]={},league[45]={};
  int side=-1;
  bool timed=false,sp=false,completed=false;
  void add(Batch& out,bool future){
    if(out.count>=3 || !sp || !team[0][0] || !team[1][0])return;
    if(future?strcmp(state,"pre")!=0:(!completed || !score[0][0] || !score[1][0]))return;
    int y,m,d,h,n;
    if(sscanf(date,"%d-%d-%dT%d:%d",&y,&m,&d,&h,&n)!=5)return;
    if(h<3){
      h+=24;
      if(--d==0){
        const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
        if(--m==0){m=12;y--;}
        if(m<1 || m>12)return;
        d=days[m-1]+(m==2 && y%4==0 && (y%100!=0 || y%400==0));
      }
    }
    Card &c=out.list[out.count++];
    char game[48];
    if(future)snprintf(game,sizeof game,"%s x %s",team[0],team[1]);
    else snprintf(game,sizeof game,"%s %s-%s %s",team[0],score[0],score[1],team[1]);
    snprintf(c.title,sizeof c.title,"%s",game);
    char hour[20]="A definir";
    if(timed)snprintf(hour,sizeof hour,"%02d:%02d",h-3,n);
    snprintf(c.detail,sizeof c.detail,"%02d/%02d/%04d %s  %s",d,m,y,future?hour:"Final",league);
  }
};
// Bounded streaming reader. No allocation proportional to the ESPN season.
struct Reader {
  Source kind;
  Batch out;
  Rss rss;
  Forecast forecast;
  Match match;
  char path[24][32]={},key[40]={},word[120]={};
  int depth=0,len=0,events=0,competitors=0;
  bool object[24]={};
  bool quoted=false,escape=false,isKey=false,broken=false,seen=false,closed=false;
  explicit Reader(Source type):kind(type){}
  bool done()const{return kind==NEWS?out.count==4:kind!=WEATHER && out.count==3;}
  void emit(){
    word[len]=0;len=0;
    if(isKey){snprintf(key,sizeof key,"%.39s",word);isKey=false;return;}
    if(depth<=0)return;
    const char *par=path[depth-1];
    if(kind==WEATHER){forecast.value(par,key,word);return;}
    if(!events || depth<=events)return;
    if(depth==events+1){
      if(!strcmp(key,"date"))snprintf(match.date,sizeof match.date,"%.31s",word);
      if(!strcmp(key,"timeValid"))match.timed=!strcmp(word,"true");
    }
    if(!strcmp(par,"league") && !strcmp(key,"name"))plain(match.league,sizeof match.league,word);
    if(!strcmp(par,"type") && depth>1 && !strcmp(path[depth-2],"status")){
      if(!strcmp(key,"state"))snprintf(match.state,sizeof match.state,"%.7s",word);
      if(!strcmp(key,"completed"))match.completed=!strcmp(word,"true");
    }
    if(!competitors)return;
    int i=match.side;
    if(depth==competitors+1 && !strcmp(key,"homeAway"))match.side=!strcmp(word,"home")?0:1;
    if(depth==competitors+1 && !strcmp(key,"id") && !strcmp(word,"2026"))match.sp=true;
    if(i<0)return;
    if(!strcmp(par,"team") && !strcmp(key,"abbreviation"))plain(match.team[i],sizeof match.team[i],word);
    if(!strcmp(par,"score") && !strcmp(key,"displayValue"))plain(match.score[i],sizeof match.score[i],word);
  }
  void push(char c){
    if(done() || broken)return;
    if(kind==NEWS){rss.push(c,out);return;}
    if(quoted){
      if(escape)escape=false;
      else if(c=='\\'){escape=true;return;}
      else if(c=='"'){quoted=false;emit();return;}
      if(len<119)word[len++]=c;
      return;
    }
    if(c=='"'){quoted=true;len=0;return;}
    if(c==':' || c==' ' || c=='\r' || c=='\n' || c=='\t')return;
    if(c=='{' || c=='['){
      if(depth>=24){broken=true;return;}
      if(events && depth==events)match=Match{};
      if(competitors && depth==competitors)match.side=-1;
      object[depth]=c=='{';
      snprintf(path[depth++],32,"%.31s",key);
      if(depth==2 && !strcmp(key,"events") && c=='['){events=depth;seen=true;}
      if(events && !strcmp(key,"competitors"))competitors=depth;
      key[0]=0;isKey=c=='{';return;
    }
    if(c==',' || c=='}' || c==']'){
      if(len)emit();
      if(!depth){broken=true;return;}
      if(c!=','){
        if(events && depth==events+1)match.add(out,kind==NEXT);
        if(depth==events)events=0;
        if(depth==competitors)competitors=0;
        if(--depth==0)closed=true;
      }
      key[0]=0;
      isKey=c==',' && depth && object[depth-1];
      return;
    }
    if(len<119)word[len++]=c;
  }
  bool finish(){
    if(broken)return false;
    if(kind==WEATHER && closed)forecast.finish(out);
    return out.count || (closed && seen && (kind==NEXT || kind==RESULTS));
  }
};
}
