#pragma once
// Included inside ui. Store one byte per pixel and expand only the part sent
// to the TFT. Keep indices stable across frames so pixel comparisons stay valid.
class IndexedCanvas final : public GFXcanvas8 {
  uint16_t colors[256]={};
  uint16_t used=1;
  uint8_t last=0;
  uint8_t indexFor(uint16_t c){
    if(colors[last]==c)return last;
    for(unsigned i=0;i<used;i++)if(colors[i]==c)return last=uint8_t(i);
    // The firmware uses fewer than 256 distinct RGB565 constants in total.
    // Never remap an existing index while the previous frame references it.
    if(used==256)return 0;
    colors[used]=c;
    return last=uint8_t(used++);
  }
public:
  IndexedCanvas():GFXcanvas8(128,128){}
  uint16_t rgb(uint8_t id)const{return colors[id];}
  void drawPixel(int16_t x,int16_t y,uint16_t c) override{
    GFXcanvas8::drawPixel(x,y,indexFor(c));
  }
  void drawFastHLine(int16_t x,int16_t y,int16_t w,uint16_t c) override{
    GFXcanvas8::drawFastHLine(x,y,w,indexFor(c));
  }
  void drawFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c) override{
    GFXcanvas8::drawFastVLine(x,y,h,indexFor(c));
  }
  void fillScreen(uint16_t c) override{GFXcanvas8::fillScreen(indexFor(c));}
};
