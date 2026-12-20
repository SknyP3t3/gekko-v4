#include "Gekko.h"
#include "sprites.h"
#include "intro.h"
Gekko gekko;
namespace {
using Pose=Gekko::Pose;
constexpr const char* names[]={"BOOT","IDLE","BLINK","SCANNING","SUCCESS","ERROR","SLEEP"};
constexpr uint8_t breath[]={0,1,2,1};
constexpr uint8_t glance[]={4,5,6,7,8,7,6,5};
constexpr uint16_t times[]={2400,3000,1800,3000,2400,2400,3000};
static_assert(sizeof(frames)==15*576,"Unexpected sprite size");
}

void Gekko::select(Pose pose,uint32_t now) {
  state=pose;
  since=now;
  last=0xffff;
  Serial.printf("Gekko %s\n",names[unsigned(state)]);
}
void Gekko::trigger(Pose pose,uint32_t now,uint32_t duration) {
  showing=true;
  testing=false;
  ambient=pose==Pose::Idle && duration==0;
  started=now;
  limit=duration;
  select(pose,now);
}
void Gekko::demo(uint32_t now) {
  trigger(Pose::Boot,now);
  testing=true;
  step=0;
}
void Gekko::cancel() {
  if(offset<1024) Wire.setClock(100000);
  showing=testing=ambient=false;
  offset=1024;
}

// SSD1306 horizontal mode. Reuse the driver's existing framebuffer.
// Only one 64-byte segment per poll so radio and PRG run between transfers.
bool Gekko::sendChunk(Adafruit_SSD1306& panel,uint8_t address) {
  if(offset==0) {
    const uint8_t window[]={0x00,0x21,0,127,0x22,0,7};
    Wire.beginTransmission(address);
    Wire.write(window,sizeof window);
    if(Wire.endTransmission()) return false;
  }
  Wire.beginTransmission(address);
  Wire.write(0x40);
  size_t written=Wire.write(panel.getBuffer()+offset,64);
  if(Wire.endTransmission() || written!=64) return false;
  offset+=64;
  return true;
}

bool Gekko::tick(Adafruit_SSD1306& panel,uint8_t address,uint32_t now) {
  if(!showing) return false;
  if(offset==1024) {
    if(testing && now-since>=times[step]) {
      if(++step==sizeof(times)/sizeof(times[0])) {
        Serial.println("Gekko demo complete");
        cancel();
        return false;
      }
      select(Pose(step),now);
    } else if(!testing && limit && now-started>=limit) {
      cancel();
      return false;
    }
    if(ambient) {
      if(now-started>=60000 && state!=Pose::Sleep) select(Pose::Sleep,now);
      else if(state==Pose::Idle && now-since>=5400) select(Pose::Blink,now);
      else if(state==Pose::Blink && now-since>=200) select(Pose::Idle,now);
    }
    uint32_t age=now-since;
    uint8_t frame=0, y=1;
    switch(state) {
      case Pose::Boot:
        y=age>=1400?1:1+(1400-age)*48/1400;
        frame=(age/160)%6;
        break;
      case Pose::Idle: frame=breath[(age/480)%4]; break;
      case Pose::Blink: frame=age%600<200?3:0; break;
      case Pose::Scanning: frame=glance[(age/240)%8]; break;
      case Pose::Success: frame=9+(age/360)%2; break;
      case Pose::Error: frame=11+(age/420)%2; break;
      case Pose::Sleep: frame=13+(age/900)%2; break;
    }
    uint16_t key=(uint16_t(y)<<8)|frame;
    if(last==key) return true;
    last=key;
    panel.clearDisplay();
    if(state==Pose::Boot)panel.drawBitmap(14,y,intro[frame],100,48,1);
    else panel.drawBitmap(16,y,frames[frame],96,48,SSD1306_WHITE);
    panel.fillRect(0,49,128,15,SSD1306_BLACK);
    panel.setTextColor(SSD1306_WHITE);
    panel.setTextSize(1);
    const char* label=state==Pose::Boot?"SKNY LABS":
      testing?names[unsigned(state)]:state==Pose::Sleep?"Z z z":"GEKKO 4.0";
    int x=(128-6*int(strlen(label)))/2;
    panel.setCursor(x,54);
    panel.print(label);
    panel.drawFastHLine(3,57,x-8,1);
    panel.drawFastHLine(133-x,57,x-8,1);
    for(int i=0;i<2;i++){
      int edge=i?127:0, dir=i?-1:1;
      panel.drawLine(edge,5,edge+dir*5,0,1);
      panel.drawFastVLine(edge,5,14,1);
      panel.drawFastHLine(i?114:5,0,9,1);
      panel.drawLine(edge,44,edge+dir*7,51,1);
      panel.drawFastHLine(i?100:7,51,21,1);
      panel.drawFastHLine(i?100:7,52,21,1);
      panel.drawFastHLine(i?98:6,61,24,1);
    }
    offset=0;
  }
  // Adafruit uses 400 kHz for its own transfers and restores 100 kHz.
  if(offset==0) Wire.setClock(400000);
  bool ok=sendChunk(panel,address);
  if(offset==1024 || !ok) Wire.setClock(100000);
  if(!ok) {
    Serial.println("Gekko OLED transfer failed");
    cancel();
    return false;
  }
  return true;
}
