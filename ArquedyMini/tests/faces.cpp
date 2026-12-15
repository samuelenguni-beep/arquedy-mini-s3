// Prévia sem hardware. O mesmo Portrait do firmware desenha neste canvas RGB565.
#include "../Face.h"
#include <cstdio>
#include <cstdlib>
using namespace arq;
struct Pixels {
  uint16_t px[128][128]={};
  void drawPixel(int x,int y,int c){if(x>=0 && x<128 && y>=0 && y<128)px[y][x]=c;}
  void fillCircle(int x,int y,int r,int c){
    for(int i=-r;i<=r;i++)for(int j=-r;j<=r;j++)if(i*i+j*j<=r*r+r/2)drawPixel(x+i,y+j,c);
  }
  void drawLine(int x,int y,int a,int b,int c){
    int dx=abs(a-x),dy=abs(b-y),n=dx>dy?dx:dy;
    for(int j=0;j<=n && n;j++)drawPixel(x+(a-x)*j/n,y+(b-y)*j/n,c);
  }
  void fillRoundRect(int x,int y,int w,int h,int r,int c){
    for(int i=0;i<w;i++)for(int j=0;j<h;j++){
      int a=i<r?r-i:i>=w-r?i-w+r+1:0,b=j<r?r-j:j>=h-r?j-h+r+1:0;
      if(a*a+b*b<=r*r+r/2)drawPixel(x+i,y+j,c);
    }
  }
  void drawRoundRect(int x,int y,int w,int h,int,int c){
    drawLine(x,y,x+w,y,c);drawLine(x,y+h,x+w,y+h,c);drawLine(x,y,x,y+h,c);drawLine(x+w,y,x+w,y+h,c);
  }
  void fillTriangle(int x,int y,int a,int b,int u,int v,int c){
    for(int j=0;j<=64;j++)drawLine(x+(a-x)*j/64,y+(b-y)*j/64,u,v,c);
  }
};
int main(){
  FILE *f=fopen("faces.raw","wb");if(!f)return 1;
  for(int m=0;m<MOOD_COUNT;m++){
    Portrait face;Life l;
    for(int i=0;i<32;i++){
      Pixels p;
      face.paint(p,Mood(m),1000+40*i,40*i,l,0,24631,1);
      if(i==31)fwrite(p.px,1,sizeof p.px,f);
    }
  }
  fclose(f);
}
