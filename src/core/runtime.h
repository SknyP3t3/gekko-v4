#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Gekko.h>
#include <Button.h>
#include <esp_ota_ops.h>
#include <esp_task_wdt.h>
#include <esp_sleep.h>
#include "ble_lab.h"

Adafruit_SSD1306 oled(128,64,&Wire,21);
Preferences prefs;
Button key;
bool screen=false,safe=false,storeOK=false,verified=false;
uint8_t address=0x3c;
unsigned bootMs=2400,boots=0;
int battery=0;
void record(const char* event){
  if(!storeOK)return;
  unsigned seq=prefs.getUInt("seq")+1;
  char k[10],v[96];
  snprintf(k,sizeof k,"log%u",seq%16);
  snprintf(v,sizeof v,"%u %u %lu %.54s",seq,boots,millis(),event);
  if(prefs.putString(k,v))prefs.putUInt("seq",seq);
}
bool ack(uint8_t a){
  Wire.beginTransmission(a);
  return Wire.endTransmission()==0;
}
namespace lab {
void line(int row,const char* text,bool selected){
  if(!screen)return;
  if(selected)oled.fillRect(0,row*10,128,10,1);
  oled.setTextColor(selected?0:1);
  oled.setCursor(1,row*10+1);
  for(unsigned i=0;i<21 && text[i];++i)oled.write(text[i]>=32 && text[i]<=126?text[i]:'?');
}
}
using lab::line;
void stage(const char* msg,int pc){
  if(!screen)return;
  oled.clearDisplay();
  line(0,"SKNY LABS / GEKKO",true);
#ifdef GEKKO_TALK
  line(1,"4.1 TALK / 915 MHz");
#elif defined(GEKKO_CORE)
  line(1,"4.0 CORE / V4");
#else
  line(1,"4.0 EXP   V4.2 / 915");
#endif
  line(3,msg);
  oled.drawRect(1,52,126,8,1);
  oled.fillRect(3,54,pc*122/100,4,1);
  oled.display();
}
void initBoard(){
  Serial.begin(115200);
  pinMode(0,INPUT_PULLUP);
  storeOK=prefs.begin("gekko4",false);
  boots=prefs.getUInt("boots")+1;
  if(storeOK)prefs.putUInt("boots",boots);
  bootMs=prefs.getUInt("bootms",2400);
  if(bootMs>8000)bootMs=2400;
  auto why=esp_reset_reason();
#ifdef GEKKO_TALK_V3
  bool wrongBoard=ESP.getFlashChipSize()!=8388608;
#else
  bool wrongBoard=ESP.getFlashChipSize()!=16777216 || !psramFound() || ESP.getPsramSize()<1048576;
#endif
  safe=!storeOK || !digitalRead(0) || why==ESP_RST_BROWNOUT ||
    (why>=ESP_RST_PANIC && why<=ESP_RST_WDT) || prefs.getBool("pending") ||
    wrongBoard;
  if(storeOK)prefs.putBool("pending",true);
  char s[64];
  snprintf(s,sizeof s,"reset=%d safe=%d",why,safe);
  record(s);
  if(wrongBoard)return;
  pinMode(36,OUTPUT); digitalWrite(36,LOW);
  Wire.begin(17,18);
  Wire.setTimeOut(15);
  if(oled.begin(SSD1306_SWITCHCAPVCC,address,true,false)){
    if(!ack(address) && ack(0x3d)){
      address=0x3d;
      oled.begin(SSD1306_SWITCHCAPVCC,address,false,false);
    }
    screen=ack(address);
    oled.setTextWrap(false);
  }
  if(!screen)record("OLED no ACK");
  if(screen && bootMs && !safe)gekko.trigger(Gekko::Pose::Boot,millis(),bootMs);
}
void integrity(){
  const auto* part=esp_ota_get_running_partition();
  uint8_t digest[32];
  verified=part && esp_partition_get_sha256(part,digest)==ESP_OK;
  if(!verified){safe=true; record("image check failed");}
  if(storeOK && verified)prefs.putBool("pending",false);
  if(esp_task_wdt_status(nullptr)!=ESP_OK){
    esp_task_wdt_init(12,true);
    esp_task_wdt_add(nullptr);
  }
}
