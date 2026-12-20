#pragma once
#include <math.h>
namespace weather {
struct Model {
  unsigned n=0;
  double mean=0,m2=0;
  unsigned events=0;
  bool unusual=false;
  double sigma()const{return n>1?sqrt(m2/(n-1)):0;}
  void add(double x){
    double delta=x-mean;
    unusual=n>=30 && fabs(delta)>3*sigma() && fabs(delta)>4;
    if(unusual)events++;
    mean+=delta/++n;
    m2+=delta*(x-mean);
  }
};
Model rf,temperature;
uint32_t previous=0,lastTemp=0,powerAt=0;
void tick(uint32_t now){
  if(previous!=rx::sampled){
    previous=rx::sampled;
    rf.add(rx::history[(rx::idx+95)%96]);
  }
  if(sht::good&&sht::stamp!=lastTemp){
    lastTemp=sht::stamp;temperature.add(sht::temp);
  }
  if(now-powerAt>=30000){powerAt=now;samplePower();}
}
void journal(){
  char s[60];
  snprintf(s,sizeof s,"RF n%u avg%.1f T%.1f mV%d heap%u",rf.n,rf.mean,sht::good?sht::temp:NAN,battery,ESP.getFreeHeap());
  record(s);
}
void draw(int app,unsigned page){
  Model& m=app==10&&page%2?temperature:rf;
  line(1,&m==&rf?"RF baseline / dBm":"SHT31 baseline / C");
  if(!m.n)line(2,"Awaiting samples");
  else{
    row(2,"n%u avg %.1f",m.n,m.mean);
    row(3,"SD %.2f flags %u",m.sigma(),m.events);
    line(4,app==12?"Tap save to journal":m.n<30?"Learning...":m.unusual?"Outlier":"Within threshold");
  }
}
}
