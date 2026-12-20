#pragma once
#ifdef GEKKO_CORE
namespace rx {
constexpr int result=-1;
unsigned sampled=0;
int history[96]={},idx=0;
void observe(const uint8_t*,size_t,float);
void draw(bool){line(2,"LoRa disabled");line(3,"Check PCB revision");}
}
#else
#include <RadioLib.h>
namespace rx {
Module pins(8,14,12,13);
SX1262 radio(&pins);
int result=-1;
unsigned packets=0,errors=0;
float snr=0,dbm=0;
int history[96]={},idx=0,used=0;
uint32_t sampled=0;
int sf=7;
void configure(){
  if(!result)radio.standby();
  used=idx=0;
#ifdef GEKKO_TALK
  result=radio.begin(915,500,7,5,RADIOLIB_SX126X_SYNC_WORD_PRIVATE,-9,8,1.8);
#else
  result=radio.begin(915,125,sf,5,RADIOLIB_SX126X_SYNC_WORD_PRIVATE,10,8,1.8);
#endif
  if(!result)result=radio.setDio2AsRfSwitch(true);
  if(!result)result=radio.startReceive();
  if(result)record("radio RX failed");
}
void begin(){
#ifndef GEKKO_TALK_V3
#ifdef GEKKO_TALK
  pinMode(5,OUTPUT);digitalWrite(5,LOW);
#endif
  pinMode(7,OUTPUT);digitalWrite(7,HIGH);
  pinMode(2,OUTPUT);digitalWrite(2,HIGH);
#endif
  SPI.begin(9,11,10,8);
#ifndef GEKKO_TALK
  sf=constrain(prefs.getInt("sf",7),7,12);
#endif
  configure();
}
#ifdef GEKKO_TALK
bool transmitting=false,everSent=false;
uint32_t started=0;
int completed=0;
bool ready(uint32_t now){
  return !result&&!transmitting&&(!everSent||now-started>=5000);
}
void path(bool tx){
#ifndef GEKKO_TALK_V3
  digitalWrite(5,tx?HIGH:LOW);
#endif
}
bool transmit(const uint8_t* bytes,size_t n){
  if(!ready(millis())||n>97||radio.getTimeOnAir(n)>60000)return false;
  if(radio.standby())return false;
  path(true);
  started=millis();everSent=true;
  if(radio.startTransmit(bytes,n)){
    radio.standby();path(false);result=radio.startReceive();return false;
  }
  transmitting=true;return true;
}
#endif
void observe(const uint8_t*,size_t,float);
void tick(uint32_t now){
  if(result)return;
#ifdef GEKKO_TALK
  if(transmitting){
    bool done=digitalRead(14);
    if(!done&&now-started<250)return;
    int err=radio.finishTransmit();
    path(false);transmitting=false;
    result=radio.startReceive();
    completed=done&&!err&&!result?1:-1;
    return;
  }
#endif
  if(digitalRead(14)){
    uint8_t buf[256];
    size_t n=radio.getPacketLength();
    if(n>255 || radio.readData(buf,n))++errors;
    else{
      packets++;snr=radio.getSNR();dbm=radio.getRSSI();
      observe(buf,n,dbm);
    }
    result=radio.startReceive();
    if(result)record("RX restart failed");
  }
  if(now-sampled>=500){
    sampled=now;
    history[idx]=int(radio.getRSSI(false));
    idx=(idx+1)%96;
    if(used<96)++used;
  }
}
void draw(bool graph){
  if(result){row(2,"RX fault %d",result);return;}
#ifdef GEKKO_TALK
  line(1,transmitting?"915 TX":"915 RX SF7 BW500");
#else
  row(1,"915 SF%d 125k RX only",sf);
#endif
  if(!graph){
    row(2,"%u OK / %u errors",packets,errors);
    if(packets)row(3,"%.0fdBm SNR %.1f",dbm,snr);
#ifdef GEKKO_TALK
    if(used)row(4,"Live %d dBm",history[(idx+95)%96]);
#else
    line(4,"Tap change SF");
#endif
  }else if(used){
    row(2,"%d dBm / 0.5s",history[(idx+95)%96]);
    for(int i=0;i<used;i++)
      oled.drawPixel(14+i,48-constrain((history[(idx+96-used+i)%96]+140)/5,0,17),1);
  }
}
}
#endif
