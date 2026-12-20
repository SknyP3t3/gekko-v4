#pragma once
#include <stdint.h>
#include <string.h>

namespace lab {
struct Advert {
  uint8_t address[6],kind;
  int8_t rssi;
  char name[21],service[33];
  void parse(const uint8_t* data,size_t n) {
    while(n) {
      const unsigned len=*data++;
      --n;
      if(!len || len>n) break;
      uint8_t type=data[0];
      if(type==9 || (type==8 && !name[0])) {
        unsigned i=0;
        for(;i+1<len && i<20;i++) {
          auto c=data[i+1];
          name[i]=(c>=32 && c<=126)?char(c):'?';
        }
        name[i]=0;
      }
      unsigned size=(type==2 || type==3 || type==0x16)?2:
                    (type==4 || type==5 || type==0x20)?4:
                    (type==6 || type==7 || type==0x21)?16:0;
      if(size && size<len && !service[0]) {
        const char* hex="0123456789ABCDEF";
        for(unsigned i=0;i<size;i++) {
          service[2*i]=hex[data[size-i]>>4];
          service[2*i+1]=hex[data[size-i]&15];
        }
        service[2*size]=0;
      }
      n-=len;
      data+=len;
    }
  }
};
}
