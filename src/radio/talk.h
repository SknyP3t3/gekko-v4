#pragma once
#include "message.h"
#include <gekko_pair.h>
#include <mbedtls/gcm.h>
namespace talk {
#ifdef GEKKO_TALK_V3
constexpr unsigned self=3,peer=4;
#else
constexpr unsigned self=4,peer=3;
#endif
uint32_t epoch=0,seq=0,remoteBoot=0,remoteSeq=0;
Alert incoming,outgoing;
char inbox[4][limit+1]={};
unsigned count=0,choice=0;
bool notify=false;
const char* status="Listening";
const char* choices[]={"Back","Call alert","Hello!","Received","Where are you?","On my way","All good","Yes","No","Inbox 1","Inbox 2","Inbox 3","Inbox 4"};
void init(){
  auto old=prefs.getULong64("talkRx");
  remoteBoot=old>>32;remoteSeq=uint32_t(old);
  uint32_t next=prefs.getUInt("talkBoot")+1;
  if(next&&prefs.putUInt("talkBoot",next)==4)epoch=next;
  else status="Storage error";
}
void receive(const uint8_t*p,size_t n){
  if(!envelope(p,n,peer,remoteBoot,remoteSeq))return;
  uint8_t b[5+limit];size_t len=n-head-tag;
  mbedtls_gcm_context g;mbedtls_gcm_init(&g);
  int r=mbedtls_gcm_setkey(&g,MBEDTLS_CIPHER_ID_AES,pairKey,256);
  if(!r)r=mbedtls_gcm_auth_decrypt(&g,len,p+4,12,p,head,p+head+len,tag,p+head,b);
  mbedtls_gcm_free(&g);
  if(r||!payload(b,len))return;
  auto boot=get(p+8),serial=get(p+12);
  if(prefs.putULong64("talkRx",uint64_t(boot)<<32|serial)!=8)return;
  remoteBoot=boot;remoteSeq=serial;
  uint32_t token=get(b+1),now=millis();
  if(b[0]==Text){
    memmove(inbox+1,inbox,3*sizeof inbox[0]);
    memcpy(inbox[0],b+5,len-5);inbox[0][len-5]=0;
    if(count<4)++count;
    status="Message received";
  }else if(b[0]==Ring){
    incoming.set(token,now);status="Incoming alert";
  }else if(outgoing.matches(token,now)){
    status=b[0]==Accept?"Alert accepted":"Alert declined";outgoing.id=0;
  }else return;
  notify=true;
}
bool send(Kind k,const char*text=""){
  uint32_t now=millis();
  if(!epoch||seq==UINT32_MAX){status="Storage error";return false;}
  if(!rx::ready(now)){status=rx::result?"Radio fault":"Wait 5s / retry";return false;}
  unsigned n=strlen(text);
  if(n>limit)return false;
  uint32_t token=0;
  if(k==Ring)token=esp_random()|1;
  if(k==Accept||k==Decline){
    if(!incoming.active(now))return false;
    token=incoming.id;
  }
  uint8_t p[head+5+limit+tag]={'G','K','T','1'},b[5+limit]={uint8_t(k)};
  put(p+4,self);put(p+8,epoch);put(p+12,++seq);
  put(b+1,token);memcpy(b+5,text,n);
  if(!payload(b,n+5))return false;
  mbedtls_gcm_context g;mbedtls_gcm_init(&g);
  int r=mbedtls_gcm_setkey(&g,MBEDTLS_CIPHER_ID_AES,pairKey,256);
  if(!r)r=mbedtls_gcm_crypt_and_tag(&g,MBEDTLS_GCM_ENCRYPT,n+5,p+4,12,p,head,b,p+head,tag,p+head+5+n);
  mbedtls_gcm_free(&g);
  if(r||!rx::transmit(p,head+5+n+tag)){status="Send failed";return false;}
  if(k==Ring)outgoing.set(token,now);
  if(k==Accept||k==Decline)incoming.id=0;
  status="Sending...";return true;
}
void tick(){
  uint32_t now=millis();
  if(rx::completed){status=rx::completed==1?"Sent / unconfirmed":"TX failed";rx::completed=0;}
  if(incoming.id&&!incoming.active(now)){incoming.id=0;status="Missed alert";choice=0;}
  if(outgoing.id&&!outgoing.active(now)){outgoing.id=0;status="No answer"; }
}
bool press(Event e){
  if(incoming.active(millis())){
    if(e==Tap)choice=!choice;
    else if(send(choice?Decline:Accept))choice=0;
    return false;
  }
  if(e==Tap){choice=(choice+1)%(9+count);return false;}
  if(!choice)return true;
  if(choice>=9)choice=0;
  else if(send(choice==1?Ring:Text,choice==1?"":choices[choice]))choice=0;
  return false;
}
void draw(){
  line(0,"GEKKO CHAT  /  915",true);
  line(1,rx::result?"Radio fault":status);
  if(incoming.active(millis())){
    line(2,"Call alert / no audio");
    line(3,"Accept",choice==0);line(4,"Decline",choice!=0);
    line(5,"Tap next  Hold reply");return;
  }
  unsigned i=choice>=9?choice-9:0;
  if(count)for(int j=0;j<3;j++)row(j+2,"%.20s",inbox[i]+20*j);
  else {row(2,"V%u to V%u",self,peer);line(3,"Tap to choose");line(4,"Hold to confirm");}
  row(5,choice>0&&choice<9?"Hold TX: %.12s":"Hold: %s",choices[choice]);
}
}
