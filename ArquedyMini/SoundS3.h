#pragma once
#include <ESP_I2S.h>
#include <Wire.h>
#include <atomic>
namespace sound {
constexpr int amp=1, rate=22050;
I2SClass bus;
TaskHandle_t worker=nullptr;
std::atomic<int> volume{60};
std::atomic<bool> busy{false};
bool quiet=false;
enum Cue { START=1, PAT, RING, CLICK, BLOOM, DROPS, JOY, MISS, RESTING, PURR, GIGGLE, WHIRL, GRUMBLE };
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
      samples[2*j]=samples[2*j+1]=int16_t(120.f*volume.load()*gain*sinf(6.2831853f*hz*i/rate));
    }
    if(bus.write((uint8_t*)samples,len*4)!=size_t(len*4))return;
  }
}
void run(void*){

  for(;;){
    uint32_t cue=0;
    if(xTaskNotifyWait(0,UINT32_MAX,&cue,portMAX_DELAY)){
      busy=true;digitalWrite(amp,LOW);
      if(cue==START){note(523,85);note(659,85);note(784,150);}
      if(cue==PAT){note(740,60);note(988,85);}
      if(cue==RING){note(880,160);note(0,65);note(1175,240);}
      if(cue==BLOOM){note(523,170,true);note(659,190,true);note(784,230,true);note(1047,460,true);}
      if(cue==DROPS){note(988,240,true);note(784,270,true);note(587,490,true);}
      if(cue==JOY){note(659,90,true);note(988,180,true);}
      if(cue==MISS){note(587,170,true);note(440,260,true);}
      if(cue==RESTING){note(392,190,true);note(330,270,true);}
      if(cue==PURR)for(int k=0;k<6;k++)note(184+18*(k%2),42,true);
      if(cue==GIGGLE)for(int k=0;k<4;k++)note(630+140*(k%2)+k*42,56,true);
      if(cue==WHIRL)for(int k=0;k<9;k++)note(420+80*(4-abs(4-k)),32,true);
      if(cue==GRUMBLE)for(int k=0;k<5;k++)note(380-40*k,45,true);
      if(cue==CLICK)note(660,28);
      note(0,120); // drain DMA before muting the amplifier
      digitalWrite(amp,HIGH);busy=false;
    }
  }
}
void play(Cue cue){
  if(worker && !quiet && volume.load())xTaskNotify(worker,cue,cue==CLICK?eSetValueWithoutOverwrite:eSetValueWithOverwrite);
}
// Before deep sleep: quiet the codec (setup() runs codec() again on the next boot).
void sleep(){
  for(int i=0;i<100 && busy;i++)delay(10);
  const uint8_t off[][2]={{0x32,0},{0x17,0},{0x0e,0xff},{0x12,0x02},{0x14,0},{0x0d,0xfa},
    {0x15,0},{0x02,0x10},{0,0},{0,0x1f},{0x01,0x30},{0x01,0}};
  for(auto &p:off)reg(p[0],p[1]);
}
void begin(){
  gpio_hold_dis(gpio_num_t(amp)); // held HIGH (muted) while the board slept
  pinMode(amp,OUTPUT);digitalWrite(amp,HIGH);
  bus.setPins(5,7,8,-1,4);
  if(!bus.begin(I2S_MODE_STD,rate,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO))return;
  if(!codec() || xTaskCreatePinnedToCore(run,"MiniSom",4096,nullptr,2,&worker,0)!=pdPASS){
    worker=nullptr;bus.end();return;
  }
  // Playback starts only after the saved volume and quiet hours are known.
}
}
