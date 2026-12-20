#pragma once
namespace sht {
uint8_t addr=0;
uint32_t stamp=0;
bool waiting=false,good=false;
float temp=0,rh=0;
uint8_t crc(const uint8_t* b){
  uint8_t v=255;
  for(int j=0;j<2;j++){
    v^=b[j];
    for(int i=0;i<8;i++)v=(v<<1)^((v&128)?0x31:0);
  }
  return v;
}
void poll(uint32_t now){
  if(!addr)return;
  if(!waiting && now-stamp>=2000){
    stamp=now;
    Wire.beginTransmission(addr);Wire.write(0x24);Wire.write(0);
    waiting=Wire.endTransmission()==0;
    if(!waiting)good=false;
  }else if(waiting&&now-stamp>=20){
    waiting=false;good=false;
    if(Wire.requestFrom(addr,size_t(6),true)!=6)return;
    uint8_t b[6];for(auto&v:b)v=Wire.read();
    if(crc(b)!=b[2]||crc(b+3)!=b[5])return;
    temp=-45+175.f*(b[0]*256+b[1])/65535;
    rh=100.f*(b[3]*256+b[4])/65535;
    good=true;
  }
}
}
