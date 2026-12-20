#pragma once
#include <stdarg.h>
void row(int n,const char* fmt,...){
  va_list args; va_start(args,fmt);
  char b[50];vsnprintf(b,sizeof b,fmt,args);va_end(args);line(n,b);
}
void samplePower(){
#if !defined(GEKKO_CORE) && !defined(GEKKO_TALK)
  pinMode(37,OUTPUT);digitalWrite(37,HIGH);
  analogSetPinAttenuation(1,ADC_2_5db);
  uint32_t sum=0;
  for(int i=0;i<18;i++){
    int mv=analogReadMilliVolts(1);
    if(i>=2)sum+=mv;
  }
  digitalWrite(37,LOW);
  battery=sum*49/160;
  if(battery<2500 || battery>4400)battery=0;
#endif
}
uint8_t bus[112],devices=0;
void probe(){
  devices=0;
  for(int a=8;a<120;a++)if(ack(a))bus[devices++]=a;
}
