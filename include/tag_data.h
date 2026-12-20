#pragma once
#include <stdint.h>
#include <string.h>
namespace lab {
inline bool pnFrame(const uint8_t* p,unsigned n,uint8_t cmd) {
  if(n<9 || p[0] || p[1] || p[2]!=255 || p[3]<2 || p[3]+7u>n ||
     uint8_t(p[3]+p[4]) || p[5]!=0xd5 || p[6]!=cmd+1 || p[6+p[3]]) return false;
  uint8_t sum=0;
  for(unsigned i=5;i<=5u+p[3];i++) sum+=p[i];
  return !sum;
}
// Type 2 TLVs, first short NFC Forum Text or URI record, printable preview.
inline const char* readNdef(const uint8_t* p,unsigned n,char (&text)[41]) {
  text[0]=0;
  while(n) {
    unsigned t=*p++; --n;
    if(!t) continue;
    if(t==0xfe) break;
    if(!n) return "Bad TLV";
    unsigned len=*p++; --n;
    if(len==255 || len>n) return "Long/truncated TLV";
    if(t!=3) { p+=len; n-=len; continue; }
    if(!len) break;
    if(len<5 || p[0]!=0xd1 || p[1]!=1 || p[2]!=len-4) return "Unsupported NDEF";
    bool uri=p[3]=='U';
    if(!uri && (p[3]!='T' || (p[4]&0x80))) return "Unsupported NDEF";
    unsigned skip=5+(uri?0:(p[4]&63));
    if(skip>len) return "Bad NDEF length";
    const char* prefixes[]={"","http://www.","https://www.","http://","https://"};
    if(uri && p[4]>4) return "URI prefix unknown";
    size_t j=uri?strlen(prefixes[p[4]]):0;
    if(j) memcpy(text,prefixes[p[4]],j);
    while(skip<len && j<40) {
      uint8_t ch=p[skip++];
      text[j++]=ch>=32 && ch<=126?char(ch):'?';
    }
    text[j]=0;
    return uri?"URI preview":"Text preview";
  }
  return "No NDEF";
}
inline bool blankTag(const uint8_t* data) {
  // Require all 144 user bytes blank or a zero-length NDEF TLV.
  unsigned i=(data[0]==3 && data[1]==0 && data[2]==0xfe)?3:0;
  for(;i<144;i++) if(data[i]) return false;
  return true;
}
constexpr uint8_t message[]={3,11,0xd1,1,7,'T',2,'e','n','S','K','N','Y',0xfe,0,0};
}
