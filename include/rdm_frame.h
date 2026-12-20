#pragma once
#include <stdint.h>
#include <string.h>
namespace lab {
struct RdmFrame {
  uint8_t bytes[6]{};
  int position=-1;
  uint32_t last=0;
  int push(uint8_t ch,uint32_t now) {
    if(now-last>100) position=-1;
    last=now;
    if(ch==2) { position=0; return 0; }
    if(position<0) return 0;
    if(position==12) {
      position=-1;
      uint8_t sum=0;
      for(auto b:bytes) sum^=b;
      return ch==3 && !sum?1:-1;
    }
    int v=ch>='0' && ch<='9'?ch-'0':ch>='A' && ch<='F'?ch-'A'+10:
          ch>='a' && ch<='f'?ch-'a'+10:-1;
    if(v<0) { position=-1; return -1; }
    if(position&1) bytes[position/2]|=v;
    else bytes[position/2]=uint8_t(v<<4);
    ++position;
    return 0;
  }
};
struct Inventory {
  uint8_t ids[16][5]{};
  unsigned count=0;
  int add(const uint8_t* id) {
    for(unsigned i=0;i<count;i++) if(!memcmp(ids[i],id,5)) return -1;
    if(count==16) return -2;
    memcpy(ids[count],id,5);
    return count++;
  }
};
}
