#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include "expansion.h"
#include "tag_data.h"

namespace lab {
class PnLink {
  Wiring pins{};
  SPIClass spi{HSPI};
  bool opened=false, ack=false;
  uint8_t cmd=0, used=0;
  uint32_t sent=0;
  void select(uint8_t op) {
    spi.beginTransaction(SPISettings(1000000,LSBFIRST,SPI_MODE0));
    digitalWrite(pins.d,LOW);
    spi.transfer(op);
  }
  void release() {
    digitalWrite(pins.d,HIGH);
    spi.endTransaction();
  }
  int receive() {
    unsigned n=ack?6:sizeof frame;
    if(pins.link==Link::Hsu) {
      while(used<n && Serial1.available()) {
        frame[used++]=Serial1.read();
        if(!ack && used>=5 && used>=frame[3]+7) break;
      }
      if(used==n || (!ack && used>=5 && used>=frame[3]+7)) return used;
      return 0;
    }
    if(pins.link==Link::I2c) {
      if(Wire1.requestFrom(uint8_t(0x24),size_t(1),true)!=1) return -1;
      if(!(Wire1.read()&1)) return 0;
      if(Wire1.requestFrom(uint8_t(0x24),size_t(n+1),true)!=n+1 || Wire1.read()!=1) return -1;
      for(unsigned i=0;i<n;i++) frame[i]=Wire1.read();
    } else {
      select(2);
      uint8_t ready=spi.transfer(0);
      release();
      if(ready!=1) return 0;
      select(3);
      for(unsigned i=0;i<n;i++) frame[i]=spi.transfer(0);
      release();
    }
    return n;
  }
public:
  uint8_t frame[48]{};
  const char* error=nullptr;
  bool begin(const Wiring& w) {
    if(!w.valid() || w.link==Link::Off) return false;
    pins=w;
    if(w.link==Link::Hsu) {
      if(!opened) Serial1.begin(115200,SERIAL_8N1,w.a,w.b);
      if(!Serial1) return false;
      for(int i=0;i<128 && Serial1.available();i++) Serial1.read();
      const uint8_t wake[]={0x55,0x55,0,0,0};
      Serial1.write(wake,sizeof wake);
    } else if(w.link==Link::I2c) {
      if(!opened && !Wire1.begin(w.a,w.b,100000)) return false;
      Wire1.setTimeOut(15);
    } else {
      pinMode(w.d,OUTPUT);
      digitalWrite(w.d,HIGH);
      if(!opened) spi.begin(w.a,w.b,w.c,w.d);
      digitalWrite(w.d,LOW); // Held across the non-blocking startup interval.
    }
    opened=true;
    return true;
  }
  void awake() { if(pins.link==Link::Spi) digitalWrite(pins.d,HIGH); }
  bool send(const uint8_t* body,unsigned n) {
    if(!n || n>20) return false;
    uint8_t packet[28]={0,0,255,uint8_t(n+1),uint8_t(255-n),0xd4};
    memcpy(packet+6,body,n);
    for(unsigned i=5;i<6+n;i++) packet[6+n]-=packet[i];
    cmd=body[0]; ack=true; used=0; sent=millis();
    if(pins.link==Link::Hsu) return Serial1.write(packet,n+8)==n+8;
    if(pins.link==Link::I2c) {
      Wire1.beginTransmission(0x24);
      Wire1.write(packet,n+8);
      return Wire1.endTransmission()==0;
    }
    select(1);
    for(unsigned i=0;i<n+8;i++) spi.transfer(packet[i]);
    release();
    return true;
  }
  int poll() {
    if(millis()-sent>1400) { error="PN532 timeout"; return -1; }
    int n=receive();
    if(n<0) { error="PN532 bus error"; return -1; }
    if(!n) return 0;
    used=0;
    if(ack) {
      const uint8_t expected[]={0,0,255,0,255,0};
      if(n!=6 || memcmp(frame,expected,6)) { error="PN532 bad ACK"; return -1; }
      ack=false;
      return 0;
    }
    if(!pnFrame(frame,n,cmd)) { error="Bad PN532 frame"; return -1; }
    return 1;
  }
};
}
