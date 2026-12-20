#pragma once
#include "hardware/board.h"
#include "radio/rx.h"
#include "wifi/survey.h"
#include "mesh/link.h"
#include <ArduinoJson.h>
#include "nfc_lab.h"
#include "rfid_lab.h"
#include "sensors/sht.h"
#include "scripting/run.h"
#include "experiments/weather.h"
#ifdef GEKKO_TALK
#include "radio/talk.h"
#endif
void rx::observe(const uint8_t*p,size_t n,float db){
#ifdef GEKKO_TALK
  talk::receive(p,n);
#else
  link4::receive(p,n,db);
#endif
}
void listen(){link4::init();
  sht::addr=ack(0x44)?0x44:ack(0x45)?0x45:0;
#ifndef GEKKO_CORE
  rx::begin();
#ifdef GEKKO_TALK
  talk::init();
#endif
#endif
}
void service(uint32_t now){
#ifndef GEKKO_CORE
  rx::tick(now);
#ifdef GEKKO_TALK
  talk::tick();
#endif
#endif
  survey::poll();lab::ble::poll();
  lab::nfc::poll();lab::rfid::poll();sht::poll(now);script::tick(now);weather::tick(now);}
void enter(int app){
#ifdef GEKKO_TALK
  if(app==4)talk::choice=0;
#endif
  if(app==1)survey::scan();if(app==2)lab::ble::open();if(app==5)probe();}
extern bool inside;
#include "integration/api.h"
void action(int app){
  if(app==9)usb::arm();
#if !defined(GEKKO_CORE) && !defined(GEKKO_TALK)
  if(app==0){rx::sf=rx::sf==12?7:rx::sf+1;rx::configure();if(!rx::result)prefs.putInt("sf",rx::sf);}
#endif
  if(app==12)weather::journal();
  if(app==13){
    if(script::running)script::stop("Stopped");
    else if(!script::run(prefs.getString("script","").c_str()))script::state="Upload via USB";
  }
  if(app==15){bootMs=bootMs?0:2400;prefs.putUInt("bootms",bootMs);}
}
void drawApp(int app,unsigned page){
  if(app==0||app==3)rx::draw(app==3);
  else if(app==1)survey::draw(page);
  else if(app==4||app==11){
    #ifdef GEKKO_CORE
    line(2,"LoRa disabled");return;
#endif
    line(1,"GEKKO LINK / RX");
    if(sizeof(groupKey)!=32)line(2,"No lab key installed");
    else row(2,"Live peers %u",link4::count(app==11?3:-1));
    line(3,app==11?"Heartbeat only":"No relay / TX");
    line(4,"30s receive timeout");
  }else if(app==8){
    line(1,link4::cryptoOK?"SHA256 vector OK":"SHA256 failed");
    row(2,"64 hashes %uus",link4::bench);
    row(3,"RNG %08x",esp_random());
  }else if(app==10||app==12)weather::draw(app,page);
  else if(app==7){
    if(sht::good){row(1,"Temp %.2f C",sht::temp);row(2,"RH %.1f %%",sht::rh);}
    else line(2,"No SHT31 reading");
  }else if(app==13){
    line(1,"GEKKOSCRIPT");line(2,script::state);line(4,"Tap run / stop");
  }else if(app==5){
    row(1,"I2C responders %u",devices);
    if(devices)row(2,"Tap next  0x%02X",bus[page%devices]);
    row(3,"PRG GPIO0 = %d",digitalRead(0));
    if(battery)row(4,battery<3400?"LOW est %d mV":"VBAT est %d mV",battery);
    else line(4,"Battery ADC off");
  }
}
