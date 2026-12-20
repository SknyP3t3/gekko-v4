#pragma once
#include <stdint.h>
#include <string.h>
namespace talk {
enum Kind:uint8_t {Text=1,Ring,Accept,Decline};
constexpr unsigned limit=60,head=16,tag=16;
inline void put(uint8_t*p,uint32_t n){
  for(int i=3;i>=0;--i){p[i]=uint8_t(n);n>>=8;}
}
inline uint32_t get(const uint8_t*p){
  return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];
}
inline bool validText(const char*p,size_t n){
  if(!p||!n||n>limit)return false;
  for(size_t i=0;i<n;++i)if(p[i]<32||p[i]>126)return false;
  return true;
}
// GKT1 | sender | boot counter | sequence | encrypted kind,replyTo,text | tag
inline bool envelope(const uint8_t*p,size_t n,unsigned peer,uint32_t boot,uint32_t seq){
  if(n<head+tag+5||n>head+tag+5+limit||memcmp(p,"GKT1",4)||get(p+4)!=peer)return false;
  auto b=get(p+8),s=get(p+12);
  return b&&s&&(b>boot||(b==boot&&s>seq));
}
inline bool payload(const uint8_t*p,size_t n){
  if(n<5)return false;
  uint32_t reply=get(p+1);
  if(p[0]==Text)return !reply&&validText((const char*)p+5,n-5);
  return n==5 && reply && (p[0]==Ring||p[0]==Accept||p[0]==Decline);
}
struct Alert{
  uint32_t id=0,stamp=0;
  bool active(uint32_t now)const{return id && now-stamp<60000;}
  bool matches(uint32_t value,uint32_t now)const{return active(now)&&id==value;}
  void set(uint32_t value,uint32_t now){id=value;stamp=now;}
};
}
