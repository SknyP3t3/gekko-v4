#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace link4 {
inline uint32_t be(const uint8_t* p){
  return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];
}
struct Peer{
  uint32_t id,high,seen;
  int strength;
  uint8_t role;
  bool live;
  bool fresh(uint32_t now)const{return live && now-seen<30000;}
};
inline bool valid(const uint8_t*p,size_t n){
  return n==34 && !memcmp(p,"GKL1",4) && be(p+4)!=0 && be(p+12)!=0;
}
inline int slot(Peer* peers,int cap,uint32_t id,uint32_t seq){
  int freeIndex=-1;
  for(int i=0;i<cap;i++){
    if(peers[i].id==id)return seq>peers[i].high?i:-1;
    if(!peers[i].id && freeIndex<0)freeIndex=i;
  }
  return freeIndex;
}
}
