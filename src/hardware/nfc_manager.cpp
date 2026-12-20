#include "nfc_lab.h"
#include "pn_link.h"

namespace lab { namespace nfc {
namespace {
enum Stage { Absent, Ready, Wake, Firmware, Sam, Retries, Find, Header, Data,
             Version, Write, Verify, FieldOff, Info, ConfirmWrite, Failed };
Stage stage=Absent, afterOff=Info;
PnLink link;
Wiring board{};
uint8_t uid[10],uidLen=0, memory[144], chunk=0, page=0, memoryChunks=0;
uint32_t startTime=0;
bool pendingWrite=false, writable=false, connected=false, detail=false, field=false;
const char* result="Not probed";
char tech[22], text[41], fw[22];
void failure(const char* msg) {
  stage=Failed; result=msg; writable=pendingWrite=false;
}
void command(Stage next,const uint8_t* p,unsigned n) {
  stage=next;
  if(!link.send(p,n)) failure("PN532 send failed");
}
void finish(const char* msg,Stage next=Info) {
  result=msg; afterOff=next; pendingWrite=false;
  const uint8_t off[]={0x32,1,0};
  command(FieldOff,off,sizeof off);
}
void readPages(Stage next,uint8_t first) {
  const uint8_t c[]={0x40,1,0x30,first};
  command(next,c,sizeof c);
}
void find() {
  const uint8_t c[]={0x4a,1,0}; // One ISO 14443-A target at 106 kbit/s.
  field=true;
  command(Find,c,sizeof c);
}
void writePage() {
  // Commit the TLV header last. Never address locks, CC or configuration pages.
  uint8_t c[]={0x40,1,0xa2,uint8_t(4+page),0,0,0,0};
  memcpy(c+4,message+4*page,4);
  command(Write,c,sizeof c);
}
void step(const uint8_t* p,unsigned n) {
  if(stage>=Header && stage<=Verify && (!n || p[0])) {
    finish("Tag I/O failed",Failed); return;
  }
  switch(stage) {
    case Firmware: {
      if(n<4 || p[0]!=0x32) { failure("Not PN532"); break; }
      connected=true;
      snprintf(fw,sizeof fw,"PN532 %u.%u",p[1],p[2]);
      const uint8_t c[]={0x14,1,0x14,0};
      command(Sam,c,sizeof c); break;
    }
    case Sam: {
      const uint8_t c[]={0x32,5,0xff,1,1};
      command(Retries,c,sizeof c); break;
    }
    case Retries: find(); break;
    case Find: {
      if(!n || !p[0]) { finish("No tag / tap retry",Ready); break; }
      if(n<6 || p[1]!=1 || (p[5]!=4 && p[5]!=7 && p[5]!=10) || n<6u+p[5]) {
        finish("Bad target data",Failed); break;
      }
      if(pendingWrite && (uidLen!=p[5] || memcmp(uid,p+6,uidLen))) {
        finish("Tag changed",Failed); break;
      }
      uidLen=p[5]; memcpy(uid,p+6,uidLen);
      snprintf(tech,sizeof tech,"ISO14443A SAK %02X",p[4]);
      if(p[4]!=0 || uidLen!=7) { finish("UID only"); break; }
      readPages(Header,0); break;
    }
    case Header: {
      if(n!=17 || p[13]!=0xe1 || (p[14]>>4)!=1 || p[15]<2 || (p[16]&0xf0)) {
        finish("No Type 2 NDEF"); break;
      }
      strcpy(tech,"Type 2 / 14443A");
      writable=p[15]==0x12 && !p[16] && !p[11] && !p[12] && uid[0]==4;
      // Limit reads to whole 16-byte windows inside the advertised area.
      memory[0]=0;
      chunk=0;
      memoryChunks=min(9,int(p[15]/2));
      readPages(Data,4); break;
    }
    case Data:
      if(n!=17) { finish("Short page read",Failed); break; }
      memcpy(memory+16*chunk,p+1,16);
      if(++chunk<memoryChunks) { readPages(Data,4+4*chunk); break; }
      if(writable && blankTag(memory)) {
        const uint8_t c[]={0x40,1,0x60};
        command(Version,c,sizeof c);
      } else {
        writable=false;
        if(pendingWrite) finish("No longer blank",Failed);
        else finish(readNdef(memory,16*chunk,text));
      }
      break;
    case Version: {
      const uint8_t expected[]={0,4,4,2,1,0,0x0f,3};
      writable=n==9 && !memcmp(p+1,expected,8);
      if(!writable) { finish("Read only"); break; }
      strcpy(tech,"NTAG213 / Type 2");
      if(!pendingWrite) finish("Blank / tap write");
      else { page=3; writePage(); }
      break;
    }
    case Write:
      if(page) { --page; writePage(); }
      else readPages(Verify,4);
      break;
    case Verify:
      writable=false;
      if(n==17 && !memcmp(p+1,message,16)) { strcpy(text,"SKNY"); finish("Write verified"); }
      else finish("Verify failed",Failed);
      break;
    case FieldOff: field=false; stage=afterOff; break;
    default: failure("Unexpected reply");
  }
}
}
void open(const Wiring& w) {
  board=w; connected=writable=pendingWrite=detail=false;
  text[0]=fw[0]=tech[0]=0; uidLen=0;
  stage=w.link==Link::Off?Absent:Ready;
  result="Tap probe + read";
  if(!w.valid()) failure("Check wiring config");
}
bool handle(Event e) {
  if(stage==ConfirmWrite) {
    if(e==Tap) { stage=Info; return false; }
    pendingWrite=true; writable=false; find(); return false;
  }
  if(stage>=Wake && stage<=FieldOff) return false;
  if(e==Hold || stage==Absent) return true;
  if(stage==Info && writable) { stage=ConfirmWrite; return false; }
  if(stage==Info && text[0] && !detail) { detail=true; return false; }
  open(board);
  if(stage==Ready) {
    if(!link.begin(board)) failure("Bus init failed");
    else { startTime=millis(); stage=Wake; }
  }
  return false;
}
bool poll() {
  if(stage<Wake || stage>FieldOff) return false;
  if(stage==Wake) {
    if(millis()-startTime<30) return false;
    link.awake();
    const uint8_t c[]={2};
    command(Firmware,c,1); return true;
  }
  int r=link.poll();
  if(!r) return false;
  Stage before=stage;
  if(r<0) failure(link.error);
  else step(link.frame+7,link.frame[3]-2);
  return stage!=before && (stage==Failed || stage==Info || stage==Ready || stage==Find || stage==Write);
}
const char* status() { return connected?"PN532 seen":"No reply yet"; }
void draw() {
  line(0,"NFC / PN532",true);
  if(stage==Absent) { line(2,"NOT INSTALLED"); line(3,"No pins assigned"); }
  else if(stage==ConfirmWrite) {
    line(1,"Owned blank tag?"); line(2,"Write text SKNY");
    line(3,"Keep tag in place"); line(5,"Hold yes  Tap cancel"); return;
  } else if(stage==Info) {
    if(detail) {
      line(1,result); char part[21]{}; strncpy(part,text,20); line(2,part);
      if(strlen(text)>20) line(3,text+20);
      line(4,"Tap read again");
    } else {
      line(1,tech); char hex[21]{};
      for(unsigned i=0;i<uidLen;i++) snprintf(hex+i*2,3,"%02X",uid[i]);
      line(2,hex); line(3,result); line(4,text[0]?"Tap view NDEF":fw);
    }
  } else if(stage==Ready || stage==Failed) {
    line(1,fw[0]?fw:"PN532 diagnostics"); line(2,result);
    line(3,stage==Failed?"Tap retry":"Hold tag near reader");
    if(field) line(4,"Check RF power");
  } else {
    line(1,fw[0]?fw:"Probing reader...");
    line(3,pendingWrite?"Checking / writing":"Reading...");
    return;
  }
  line(5,"Hold back");
}
} }
