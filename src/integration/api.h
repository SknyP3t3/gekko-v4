#pragma once
namespace usb {
uint32_t pin=0,issued=0;
bool permit=false;
void arm(){
  pin=100000+esp_random()%900000;issued=millis();permit=true;
}
bool armed(){return permit && millis()-issued<30000;}
StaticJsonDocument<1152> in;
StaticJsonDocument<2048> out;
void respond(char* text){
  in.clear();out.clear();
  out["version"]=1;out["ok"]=false;
  const char* cmd=text;
  JsonObject args;
  bool json=text[0]=='{';
  if(json){
    if(deserializeJson(in,text,DeserializationOption::NestingLimit(3)) ||
      !in["version"].is<int>()||in["version"].as<int>()!=1||
      !in["command"].is<const char*>()||!in["request_id"].is<const char*>()||
      !in["arguments"].is<JsonObject>()||in.size()!=4){
      out["error"]="schema";return;
    }
    const char* id=in["request_id"];
    if(!*id||strlen(id)>32||in["request_id"].as<JsonString>().size()!=strlen(id)){
      out["error"]="id";return;
    }
    out["request_id"]=id;
    cmd=in["command"];
    if(in["command"].as<JsonString>().size()!=strlen(cmd)){out["error"]="command";return;}
    args=in["arguments"].as<JsonObject>();
  }
  auto is=[&](const char*s){return strcmp(cmd,s)==0;};
#ifdef GEKKO_TALK
  if(is("chat.send")){
    bool allowed=!safe && json && armed() && args.size()==2 &&
      args["pin"].is<uint32_t>() && args["pin"].as<uint32_t>()==pin;
    permit=false;
    const char*msg=args["text"].as<const char*>();
    if(!allowed){out["error"]="physical approval required";return;}
    if(!msg||strlen(msg)!=args["text"].as<JsonString>().size()||!talk::validText(msg,strlen(msg))){
      out["error"]="1-60 printable ASCII";return;
    }
    out["ok"]=talk::send(talk::Text,msg);out["status"]=talk::status;return;
  }
  if(is("radio.config")){out["error"]="fixed talk channel";return;}
  if((is("sleep")||is("reboot"))&&rx::transmitting){out["error"]="busy";return;}
#endif
  bool write=is("script.upload")||is("radio.config")||is("boot.config")||is("sleep")||is("reboot")||is("experiment.start")||is("experiment.stop")||is("journal.save");
  if(write){
    bool arg=is("script.upload")||is("radio.config")||is("boot.config");
    if(safe||!json||!armed()||!args["pin"].is<uint32_t>()||args["pin"].as<uint32_t>()!=pin||args.size()!=1+arg){
      permit=false;out["error"]="physical approval required";return;
    }
    permit=false;
  }else if(args.size()){out["error"]="unexpected arguments";return;}
  if(is("help"))out["commands"]="sysinfo | telemetry | radio status | sensor read | i2c scan | logs | config.backup | crypto benchmark | wifi scan | ble scan | mesh nodes";
  else if(is("system.info")||is("sysinfo")||is("telemetry")||is("diagnostics")||is("memory status")||is("battery status")||is("sensor read")||is("radio status")||is("mesh nodes")||is("crypto benchmark")||is("lora stats")||is("config.backup")||is("storage info")||is("experiment.status")){
#ifdef GEKKO_TALK
    out["target"]=talk::self==4?"Heltec V4":"Heltec V3";
    out["firmware"]="GEKKO 4.1 Talk";
    out["lora_enabled"]=!safe&&!rx::result;out["battery_adc"]=false;
    out["bw_khz"]=500;out["chat_count"]=talk::count;out["chat_state"]=talk::status;
    out["tx_active"]=rx::transmitting;
#elif defined(GEKKO_CORE)
    out["target"]="Heltec V4";out["firmware"]="GEKKO 4.0 Core";
    out["lora_enabled"]=false;out["battery_adc"]=false;
#else
    out["target"]="Heltec V4.2 profile";out["firmware"]="GEKKO 4.0 experimental";
#endif
    out["chip"]=ESP.getChipModel();out["flash"]=ESP.getFlashChipSize();out["psram"]=ESP.getPsramSize();
    out["uptime_ms"]=millis();out["safe"]=safe;out["boot_ms"]=bootMs;
    out["heap"]=ESP.getFreeHeap();out["min_heap"]=ESP.getMinFreeHeap();
    out["stack"]=uxTaskGetStackHighWaterMark(nullptr);out["reset"]=int(esp_reset_reason());
    out["image_check"]=verified;out["oled_ack"]=screen;
#ifndef GEKKO_CORE
    out["rx_status"]=rx::result;out["mhz"]=915;out["sf"]=rx::sf;
    out["rx_packets"]=rx::packets;out["rx_errors"]=rx::errors;
    if(rx::used)out["rssi"]=rx::history[(rx::idx+95)%96];
    if(rx::packets)out["snr"]=rx::snr;
#endif
    if(battery)out["vbatt_est_mv"]=battery;
    if(sht::good){out["temperature"]=sht::temp;out["rh"]=sht::rh;}
    out["ble_count"]=lab::ble::count();out["wifi_count"]=survey::total;
    out["peers"]=link4::count();out["script"]=script::state;
    out["sha_ok"]=link4::cryptoOK;out["sha64_us"]=link4::bench;
    out["rf_samples"]=weather::rf.n;if(weather::rf.n)out["rf_mean"]=weather::rf.mean;
    out["nvs_free_entries"]=prefs.freeEntries();
  }else if(is("logs")){
    auto a=out.createNestedArray("events");
    unsigned n=prefs.getUInt("seq");
    for(unsigned j=0;j<16&&j<n;j++){
      char key[12];snprintf(key,sizeof key,"log%u",(n-j)%16);
      a.add(prefs.getString(key,""));
    }
  }else if(safe){out["error"]="recovery";return;}
  else if(is("i2c scan")||is("sensor list")||is("peripherals")){
    probe();auto a=out.createNestedArray("i2c");
    for(unsigned i=0;i<devices;i++)a.add(bus[i]);
  }else if(is("wifi scan")||is("ble scan")){
    if(survey::busy||lab::ble::busy()||inside){out["error"]="return to menu / busy";return;}
    if(is("wifi scan")){survey::scan();if(survey::total==-2){out["error"]="wifi";return;}}
    else {lab::ble::open();lab::ble::handle(Hold);if(!lab::ble::busy()){out["error"]="ble";return;}}
  }else if(is("script.upload")){
    script::Program tmp;
    const char*s=args["source"].as<const char*>();
    if(!s||strlen(s)!=args["source"].as<JsonString>().size()||!tmp.parse(s)||prefs.putString("script",s)!=strlen(s)){out["error"]="script or storage";return;}
  }else if(is("experiment.start")){
    if(!script::run(prefs.getString("script","").c_str())){out["error"]="busy or missing";return;}
  }else if(is("experiment.stop"))script::stop("USB stop");
  else if(is("journal.save"))weather::journal();
  else if(is("radio.config")){
#ifdef GEKKO_CORE
    out["error"]="LoRa disabled";return;
#else
    int v=args["sf"]|0;
    if(v<7||v>12){out["error"]="sf";return;}
    rx::sf=v;rx::configure();
    if(rx::result||!prefs.putInt("sf",v)){out["error"]="radio or storage";return;}
#endif
  }else if(is("boot.config")){
    int v=args["ms"]|-1;
    if(v<0||v>8000||!prefs.putUInt("bootms",v)){out["error"]="boot interval";return;}
    bootMs=v;
  }else if(is("sleep")||is("reboot")){
    record(cmd);
    if(is("reboot"))ESP.restart();
#ifndef GEKKO_CORE
    rx::radio.sleep();
#endif
    if(screen)oled.ssd1306_command(SSD1306_DISPLAYOFF);
    esp_sleep_enable_timer_wakeup(60000000ULL);esp_deep_sleep_start();
  }else{out["error"]="unknown";return;}
  out["ok"]=true;
}
}
void terminal(){
  static char buf[513];static unsigned used=0;static bool invalid=false;
  for(int i=0;i<64 && Serial.available();i++){
    int c=Serial.read();
    if(c=='\n'){
      buf[used]=0;
      if(invalid)Serial.println("{\"version\":1,\"ok\":false,\"error\":\"line\"}");
      else if(used){
        usb::respond(buf);
        if(usb::out.overflowed())Serial.println("{\"version\":1,\"ok\":false,\"error\":\"capacity\"}");
        else {serializeJson(usb::out,Serial);Serial.println();}
      }
      invalid=false;used=0;break;
    }
    if(c=='\r')continue;
    if(c<32||c>126||used==512)invalid=true;
    else buf[used++]=char(c);
  }
}
