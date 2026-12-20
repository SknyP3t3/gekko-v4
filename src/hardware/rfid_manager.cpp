#include "rfid_lab.h"
#include "rdm_frame.h"
#include <Arduino.h>
namespace lab { namespace rfid {
namespace {
Inventory tags;
RdmFrame parser;
bool running=false, seen=false;
unsigned cursor=0, bad=0;
const char* note="NOT INSTALLED";
}
void open(const Wiring& w) {
  if(!w.valid()) { note="GPIO conflict"; return; }
  if(w.rfidRx<0) { note="NOT INSTALLED"; return; }
  Serial2.begin(9600,SERIAL_8N1,w.rfidRx,-1);
  running=bool(Serial2);
  note=running?"Awaiting tag frame":"UART failed";
  parser.position=-1;
  bad=0; seen=false;
}
bool poll() {
  if(!running) return false;
  bool changed=false;
  for(int i=0;i<32 && Serial2.available();i++) {
    int r=parser.push(Serial2.read(),millis());
    if(r<0) { ++bad; changed=true; }
    if(r==1) {
      int index=tags.add(parser.bytes);
      if(!seen || index>=0 || index==-2) changed=true;
      seen=true;
      if(index>=0) cursor=index;
      note=index==-2?"Inventory full":"Valid RDM frame";
    }
  }
  return changed;
}
unsigned count() { return tags.count; }
bool handle(Event e) {
  if(e==Hold || !running) {
    if(running) Serial2.end();
    running=false;
    return true;
  }
  if(tags.count) cursor=(cursor+1)%tags.count;
  return false;
}
void draw() {
  char s[32];
  line(0,"RFID / 125K",true); line(1,note);
  if(running) {
    snprintf(s,sizeof s,"UART2 9600 bad %u",bad); line(2,s);
    if(tags.count) {
      auto* id=tags.ids[cursor];
      snprintf(s,sizeof s,"ID %02X%02X%02X%02X",id[1],id[2],id[3],id[4]);
      line(3,s);
      snprintf(s,sizeof s,"Ver %02X   %u/%u",id[0],cursor+1,tags.count);
      line(4,s);
    } else line(3,"Present owned tag");
  } else line(3,"Reader TX -> RX");
  line(5,"Tap next  Hold back");
}
} }
