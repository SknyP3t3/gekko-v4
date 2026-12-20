#pragma once
#include "frame.h"
#include <mbedtls/gcm.h>
#include <mbedtls/sha256.h>
#include <mbedtls/md.h>
#include "../config_local.h"
namespace link4 {
Peer peers[8]={};
uint32_t bench=0;
bool cryptoOK=false;
void init(){
  uint8_t hash[32];
  const uint8_t expected[]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
  uint32_t t=micros();
  for(int i=0;i<64;i++)if(mbedtls_sha256_ret((const uint8_t*)"abc",3,hash,0))return;
  bench=micros()-t;
  cryptoOK=!memcmp(hash,expected,32);
  for(int i=0;i<8;i++){
    char k[]="peer0";k[4]+=i;
    uint64_t v=prefs.getULong64(k);
    peers[i].id=v>>32;peers[i].high=uint32_t(v);
  }
}
unsigned count(int role=-1){
  unsigned n=0;
  for(auto &p:peers)if(p.fresh(millis()) && (role<0||role==p.role))++n;
  return n;
}
void receive(const uint8_t* p,size_t n,float db){
  if(!cryptoOK || sizeof(groupKey)!=32 || !valid(p,n))return;
  uint32_t id=be(p+4),seq=be(p+12);
  int i=slot(peers,8,id,seq);
  if(i<0)return;
  mbedtls_gcm_context ctx;
  mbedtls_gcm_init(&ctx);
  uint8_t msg[2];
  int r=mbedtls_gcm_setkey(&ctx,MBEDTLS_CIPHER_ID_AES,groupKey,256);
  if(!r)r=mbedtls_gcm_auth_decrypt(&ctx,2,p+4,12,p,16,p+18,16,p+16,msg);
  mbedtls_gcm_free(&ctx);
  if(r||msg[0]>6||msg[1]!=1)return;
  char k[]="peer0";k[4]+=i;
  if(prefs.putULong64(k,uint64_t(id)<<32|seq)!=8)return;
  peers[i]={id,seq,millis(),int(db),msg[0],true};
}
}
