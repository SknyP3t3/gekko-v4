#pragma once
#ifdef GEKKO_TALK
#define LINK_LABEL "Chat / Call alert"
#else
#define LINK_LABEL "Mesh Communications"
#endif
const char* apps[]={"LoRa Laboratory","WiFi Laboratory","Bluetooth Lab","RF Observatory",LINK_LABEL,"Hardware Laboratory","NFC Laboratory","Sensor Laboratory","Cryptography Lab","GEKKO Terminal","Embedded AI","Robotics Control","Experimental Physics","Applications","System Diagnostics","Configuration"};
#ifdef GEKKO_TALK
int app=4;
#elif defined(GEKKO_CORE)
int app=1;
#else
int app=0;
#endif
bool inside=false,blank=false;
unsigned page=0;
uint32_t lastInput=0,paint=0;
void statusPage(){
  char s[48];
  snprintf(s,sizeof s,"Heap %uK min %uK",ESP.getFreeHeap()/1024,ESP.getMinFreeHeap()/1024);line(1,s);
  snprintf(s,sizeof s,"Stack free %u",uxTaskGetStackHighWaterMark(nullptr));line(2,s);
  snprintf(s,sizeof s,"Boot %u reset %d",boots,esp_reset_reason());line(3,s);
  if(battery)row(4,"VBAT est %d mV",battery);else line(4,"Battery unknown");
}
void dispatch(Event e,uint32_t now){
#ifdef GEKKO_TALK
  if(!safe && talk::notify && (!inside || app==4)){
    talk::notify=false;lastInput=now;app=4;inside=true;talk::choice=0;e=None;
    if(blank&&screen)oled.ssd1306_command(SSD1306_DISPLAYON);
    blank=false;paint=now-400;
  }
#endif
  if(screen && !inside && !safe && !blank && bootMs && e==None &&
     now-lastInput>18000 && now-lastInput<90000){
    if(!gekko.visible())gekko.trigger(Gekko::Pose::Idle,now,0);
    gekko.tick(oled,address,now);
    return;
  }
  if(gekko.visible())gekko.cancel();
  if(e!=None){
    lastInput=now;
    if(blank){blank=false;if(screen)oled.ssd1306_command(SSD1306_DISPLAYON);e=None;}
    else if(!safe){
      if(!inside){
        if(e==Tap)app=(app+1)%16;
        else if((app==1&&lab::ble::busy())||(app==2&&survey::busy))return;
        else {page=0;inside=true;enter(app);}
      }else if(app==6 && page==1){if(lab::nfc::handle(e))page=0;}
      else if(app==6 && page==3){if(lab::rfid::handle(e))page=2;}
      else if(app==6 && e==Tap)page=(page+2)%6;
      else if(app==6 && page!=4){
        if(!page)lab::nfc::open(lab::wiring);else lab::rfid::open(lab::wiring);
        page++;
      }
#ifdef GEKKO_TALK
      else if(app==4)inside=!talk::press(e);
#endif
      else if(app==2)inside=!lab::ble::handle(e);
      else if(e==Hold){inside=false;usb::permit=false;}
      else {++page;action(app);}
    }
  }
  if(blank||!screen)return;
  if(now-lastInput>90000){blank=true;oled.ssd1306_command(SSD1306_DISPLAYOFF);return;}
  if(e==None && now-paint<350)return;
  paint=now;
  oled.clearDisplay();
  if(safe){
    line(0,"RECOVERY  /  USB",true);
    statusPage();line(5,"RST to retry");
  }else if(!inside){
    char title[24];
#ifdef GEKKO_TALK
    snprintf(title,sizeof title,"GEKKO 4.1     %02d/16",app+1);
#else
    snprintf(title,sizeof title,"GEKKO 4.0     %02d/16",app+1);
#endif
    line(0,title,true);
    for(int j=0;j<4;j++)line(j+1,apps[app/4*4+j],j==app%4);
    line(5,"Tap next   Hold open");
  }else if(app==6){
    if(page==1)lab::nfc::draw();
    else if(page==3)lab::rfid::draw();
    else{
      line(0,"NFC / RFID",true);line(1,"PN532",page==0);
      line(2,"RDM6300",page==2);line(3,"Back",page==4);
      line(5,"Tap next   Hold open");
    }
  }else if(app==2)lab::ble::draw();
#ifdef GEKKO_TALK
  else if(app==4)talk::draw();
#endif
  else{
    line(0,apps[app],true);line(5,"Hold back");
    if(app==14)statusPage();
    else if(app==15)line(2,bootMs?"Tap: quiet startup":"Tap: animated boot");
    else if(app==9){
      line(1,"USB CDC 115200 help");
      if(usb::armed())row(2,"PIN %06u / one use",usb::pin);
      else line(2,"Tap for USB PIN");
      line(3,"30s / trusted USB");
    }
    else drawApp(app,page);
  }
  oled.display();
}
