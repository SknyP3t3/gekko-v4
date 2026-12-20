#pragma once
#include <WiFi.h>
namespace survey {
bool busy=false;
int total=-2;
uint32_t started;
unsigned channels[15];
void scan(){
  if(busy)return;
  WiFi.scanDelete();
  memset(channels,0,sizeof channels);
  total=WiFi.scanNetworks(true,true,true,250);
  busy=total==-1;
  started=millis();
}
void poll(){
  if(!busy)return;
  total=WiFi.scanComplete();
  if(total==-1 && millis()-started<16000)return;
  if(total==-1){WiFi.mode(WIFI_OFF);total=-2;}
  busy=false;
  for(int i=0;i<total;i++){
    unsigned c=WiFi.channel(i);
    if(c<15)channels[c]++;
  }
  if(total<0)record("WiFi scan error");
}
void draw(unsigned page){
  if(busy){line(2,"Passive scan...");return;}
  if(total<=0){line(2,total?"Scan failed":"No APs");return;}
  int i=page%(total+1);
  if(i==total){
    line(1,"AP count channels 1-14");
    for(int j=1;j<=14;j++)oled.fillRect(j*8,48-min(26u,channels[j]*3),5,min(26u,channels[j]*3),1);
    return;
  }
  row(1,"%d/%d ch%d %ddBm",i+1,total,WiFi.channel(i),WiFi.RSSI(i));
  line(2,WiFi.SSID(i).length()?WiFi.SSID(i).c_str():"(hidden)");
  line(3,WiFi.BSSIDstr(i).c_str());
  const char* auth[]={"Open","WEP","WPA","WPA2","WPA/WPA2","Enterprise","WPA3","WPA2/3","WAPI","OWE"};
  unsigned a=WiFi.encryptionType(i);line(4,a<10?auth[a]:"Other");
}
}
