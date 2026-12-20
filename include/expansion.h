#pragma once
namespace lab {
enum class Link { Off, I2c, Spi, Hsu };
struct Wiring {
  Link link;
  int a,b,c,d,rfidRx;
  static bool usable(int p) {
    // Conservative range only. This is not a claim of exposed header pins.
    return p==4 || p==5 || p==6 || p==33 || p==47 || p==48;
  }
  bool valid() const {
    int pins[]={a,b,c,d,rfidRx};
    unsigned n=link==Link::Off?0:link==Link::Spi?4:2;
    for(unsigned i=0;i<5;i++) {
      if(i>=n && i<4) { if(pins[i]!=-1) return false; continue; }
      if(i==4 && pins[i]==-1) continue;
      if(!usable(pins[i])) return false;
      for(unsigned j=0;j<i;j++) if(pins[i]==pins[j]) return false;
    }
    return true;
  }
};
// I2c: SDA,SCL. Spi: SCK,MISO,MOSI,CS. Hsu: MCU RX,TX.
// Last field is always the separate RDM6300 RX pin. -1 is disconnected.
constexpr Wiring wiring{Link::Off,-1,-1,-1,-1,-1};
}
