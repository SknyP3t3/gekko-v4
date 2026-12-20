#include "../src/mesh/frame.h"
#include "../src/radio/message.h"
#include "../src/scripting/program.h"
#include <cassert>
#include <cstdio>
#define PROGMEM
#include "../lib/Gekko/intro.h"
int main(){
  uint8_t msg[97]={'G','K','T','1'};
  talk::put(msg+4,4);talk::put(msg+8,5);talk::put(msg+12,3);
  assert(talk::envelope(msg,37,4,5,2));
  assert(!talk::envelope(msg,36,4,5,2)&&!talk::envelope(msg,98,4,5,2));
  assert(!talk::envelope(msg,37,4,5,3)&&!talk::envelope(msg,37,4,6,1));
  assert(!talk::envelope(msg,37,3,0,0));
  uint8_t b[66]={talk::Text};
  memset(b+5,'a',61);
  assert(talk::payload(b,65)&&!talk::payload(b,66)&&!talk::payload(b,5));
  b[6]=0;assert(!talk::payload(b,7));
  b[0]=talk::Ring;assert(!talk::payload(b,5));
  talk::put(b+1,99);assert(talk::payload(b,5)&&!talk::payload(b,6));
  b[0]=talk::Accept;assert(talk::payload(b,5));
  b[0]=talk::Decline;assert(talk::payload(b,5));
  talk::Alert a;a.set(99,0xfffffff0);
  assert(a.matches(99,25)&&!a.matches(100,25)&&!a.matches(99,60000));
  puts("PASS: Talk frame, payload, role, replay, call token and expiry");
  using namespace link4;
  uint8_t p[34]={'G','K','L','1',0,0,0,1,0,0,0,0,0,0,0,2};
  assert(valid(p,34)&&!valid(p,33)&&!valid(p,35));
  p[15]=0;assert(!valid(p,34));
  Peer peers[2]={{1,10,0xfffffff0,0,0,true},{}};
  assert(peers[0].fresh(10)&&!peers[0].fresh(31000));
  assert(slot(peers,2,1,10)<0&&slot(peers,2,1,9)<0);
  assert(slot(peers,2,1,11)==0&&slot(peers,2,2,1)==1);
  peers[1].id=2;assert(slot(peers,2,3,1)<0);
  script::Program vm;
  assert(vm.parse("SET interval 5000;READ sensor.temperature;IF temperature > 35;ALERT;END;SEND telemetry;WAIT interval;REPEAT"));
  assert(!vm.parse("READ sensor.temperature;IF temperature > 30;ALERT"));
  assert(!vm.parse("READ sensor.temperature;WAIT interval"));
  assert(!vm.parse("READ sensor.temperature;REPEAT;ALERT"));
  assert(!vm.parse("SET interval 0;READ sensor.temperature"));
  assert(!vm.parse("SEND telemetry")&&!vm.parse("READ sensor.temperature;GPIO 7"));
  for(int i=0;i<6;i++){
    unsigned used=0;
    for(auto v:intro[i])if(v)++used;
    assert(used>100&&used<600);
    for(int j=0;j<i;j++)assert(memcmp(intro[i],intro[j],624)!=0);
  }
  puts("PASS: frame boundaries, replay, expiry, scripts, six distinct bitmaps");
}
