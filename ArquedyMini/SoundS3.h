#pragma once
#include <ESP_I2S.h>
#include <Wire.h>
#include <atomic>
namespace sound {
constexpr int amp=1, rate=22050;
I2SClass bus;
TaskHandle_t worker=nullptr;
std::atomic<bool> meter{false};
std::atomic<int> level{0};
enum Cue { START=1, PAT, RING, CLICK, BLOOM, DROPS };
bool reg(uint8_t address,uint8_t value){
  Wire.beginTransmission(0x18);Wire.write(address);Wire.write(value);
  return Wire.endTransmission()==0;
}
bool codec(){
  // ES8311 slave, MCLK=256*Fs. Clock ratios from Espressif esp-bsp/components/es8311.
  if(!reg(0,0x1f))return false;
  delay(20);
  if(!reg(0,0))return false;
  delay(20);
  const uint8_t setup[][2]={
    {0,0x80},{1,0x3f},{2,0},{3,0x10},{4,0x10},{5,0},{6,3},{7,0},{8,0xff},
    {9,0x0c},{10,0x0c},{0x0d,1},{0x0e,2},{0x12,0},{0x13,0x10},
    {0x14,0x1a},{0x17,0xbf},{0x1c,0x6a},{0x31,0},{0x32,0xb0},{0x37,8}
  };
  for(auto &p:setup)if(!reg(p[0],p[1]))return false;
  return true;
}
void note(int hz,int ms,bool soft=false){
  static int16_t samples[512];
  const int total=ms*rate/1000;
  for(int i=0;i<total;){
    int len=total-i<256?total-i:256;
    for(int j=0;j<len;j++,i++){
      int edge=i<total-i?i:total-i;
      float gain=edge<110?edge/110.f:1.f;
      if(soft){
        float tail=1.f-float(i)/total;
        gain*=0.85f*tail*tail;
      }
      samples[2*j]=samples[2*j+1]=int16_t(7200*gain*sinf(6.2831853f*hz*i/rate));
    }
    if(bus.write((uint8_t*)samples,len*4)!=size_t(len*4))return;
  }
}
void run(void*){
  static int16_t input[512];
  for(;;){
    uint32_t cue=0;
    if(xTaskNotifyWait(0,UINT32_MAX,&cue,meter?0:pdMS_TO_TICKS(80))){
      digitalWrite(amp,LOW);
      if(cue==START){note(523,85);note(659,85);note(784,150);}
      if(cue==PAT){note(740,60);note(988,85);}
      if(cue==RING){note(880,160);note(0,65);note(1175,240);}
      if(cue==BLOOM){note(523,170,true);note(659,190,true);note(784,230,true);note(1047,460,true);}
      if(cue==DROPS){note(988,240,true);note(784,270,true);note(587,490,true);}
      if(cue==CLICK)note(660,28);
      note(0,120); // drain DMA before muting the amplifier
      digitalWrite(amp,HIGH);
    }else if(meter){
      size_t count=bus.readBytes((char*)input,sizeof input)/2;
      int peak=0;
      for(size_t i=0;i<count;i++)if(abs(int(input[i]))>peak)peak=abs(int(input[i]));
      level=peak*100/32768;
      vTaskDelay(1);
    }
  }
}
void play(Cue cue){
  if(worker)xTaskNotify(worker,cue,cue==CLICK?eSetValueWithoutOverwrite:eSetValueWithOverwrite);
}
void begin(){
  pinMode(amp,OUTPUT);digitalWrite(amp,HIGH);
  bus.setPins(5,7,8,6,4);
  if(!bus.begin(I2S_MODE_STD,rate,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO))return;
  if(!codec() || xTaskCreatePinnedToCore(run,"MiniSom",4096,nullptr,2,&worker,0)!=pdPASS){
    worker=nullptr;bus.end();return;
  }
  play(START);
}
}
