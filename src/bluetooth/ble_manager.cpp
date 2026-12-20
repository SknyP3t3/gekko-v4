#include "ble_lab.h"
#include "advert.h"
#include <Arduino.h>
#include <Preferences.h>
#include <esp_bt.h>
#include <esp_bt_main.h>
#include <esp_gap_ble_api.h>
#include <atomic>

namespace lab { namespace ble {
namespace {
constexpr unsigned capacity=24;
struct Snapshot {
  uint8_t used,overflow;
  Advert rows[capacity];
};
Snapshot found{};
enum State { Ready, Configuring, Starting, Listening, Stopping, Done, Fault };
std::atomic<State> state{Ready};
portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
bool initialized=false, browsing=false, cancel=false;
unsigned cursor=0, choice=0;
uint32_t since=0, refreshed=0;
const char* note="Passive / 8 seconds";

void receive(const esp_ble_gap_cb_param_t& p) {
  auto& r=p.scan_rst;
  portENTER_CRITICAL(&guard);
  unsigned i=0;
  for(;i<found.used;i++)
    if(found.rows[i].kind==r.ble_addr_type && !memcmp(found.rows[i].address,r.bda,6)) break;
  if(i==capacity) found.overflow=1;
  else {
    auto& row=found.rows[i];
    if(i==found.used) {
      ++found.used;
      memcpy(row.address,r.bda,6);
      row.kind=r.ble_addr_type;
    }
    row.rssi=r.rssi;
    row.parse(r.ble_adv,r.adv_data_len);
  }
  portEXIT_CRITICAL(&guard);
}

void gap(esp_gap_ble_cb_event_t event,esp_ble_gap_cb_param_t* p) {
  if(event==ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT && state==Configuring) {
    state=Starting;
    if(p->scan_param_cmpl.status!=ESP_BT_STATUS_SUCCESS ||
       esp_ble_gap_start_scanning(8)!=ESP_OK) state=Fault;
  } else if(event==ESP_GAP_BLE_SCAN_START_COMPLETE_EVT && state==Starting) {
    state=p->scan_start_cmpl.status==ESP_BT_STATUS_SUCCESS?Listening:Fault;
  } else if(event==ESP_GAP_BLE_SCAN_RESULT_EVT && (state==Listening || state==Stopping)) {
    if(p->scan_rst.search_evt==ESP_GAP_SEARCH_INQ_RES_EVT) receive(*p);
    if(p->scan_rst.search_evt==ESP_GAP_SEARCH_INQ_CMPL_EVT) state=Done;
  } else if(event==ESP_GAP_BLE_SCAN_STOP_COMPLETE_EVT && state==Stopping)
    state=p->scan_stop_cmpl.status==ESP_BT_STATUS_SUCCESS?Done:Fault;
}

bool init() {
  if(initialized) return true;
  esp_bt_controller_config_t cfg=BT_CONTROLLER_INIT_CONFIG_DEFAULT();
  if(esp_bt_controller_get_status()==ESP_BT_CONTROLLER_STATUS_IDLE &&
     esp_bt_controller_init(&cfg)!=ESP_OK) return false;
  if(esp_bt_controller_get_status()!=ESP_BT_CONTROLLER_STATUS_ENABLED &&
     esp_bt_controller_enable(ESP_BT_MODE_BLE)!=ESP_OK) return false;
  if(esp_bluedroid_get_status()==ESP_BLUEDROID_STATUS_UNINITIALIZED &&
     esp_bluedroid_init()!=ESP_OK) return false;
  if(esp_bluedroid_get_status()!=ESP_BLUEDROID_STATUS_ENABLED &&
     esp_bluedroid_enable()!=ESP_OK) return false;
  initialized=esp_ble_gap_register_callback(gap)==ESP_OK;
  return initialized;
}

void start() {
  if(!init()) { note="BLE init failed"; return; }
  esp_ble_scan_params_t params{};
  params.scan_type=BLE_SCAN_TYPE_PASSIVE;
  params.own_addr_type=BLE_ADDR_TYPE_PUBLIC;
  params.scan_filter_policy=BLE_SCAN_FILTER_ALLOW_ALL;
  params.scan_interval=0x80;
  params.scan_window=0x40;
  params.scan_duplicate=BLE_SCAN_DUPLICATE_DISABLE;
  memset(&found,0,sizeof found);
  since=millis();
  cancel=false;
  state=Configuring;
  if(esp_ble_gap_set_scan_params(&params)!=ESP_OK) state=Fault;
}

void storage(bool write) {
  Preferences prefs;
  if(write && !found.used) { note="Nothing to save"; return; }
  if(!prefs.begin("skny-ble",!write)) { note=write?"Save failed":"No saved scan"; return; }
  if(write) note=prefs.putBytes("scan1",&found,sizeof found)==sizeof found?"Snapshot saved":"Save failed";
  else {
    Snapshot saved{};
    if(prefs.getBytesLength("scan1")==sizeof saved &&
       prefs.getBytes("scan1",&saved,sizeof saved)==sizeof saved && saved.used && saved.used<=capacity) {
      found=saved;
      for(auto& r:found.rows) { r.name[20]=0; r.service[32]=0; }
      browsing=true;
      cursor=0;
      note="Saved snapshot";
    } else note="No valid snapshot";
  }
  prefs.end();
}
}

unsigned count() {
  portENTER_CRITICAL(&guard);
  unsigned n=found.used;
  portEXIT_CRITICAL(&guard);
  return n;
}
void open() { choice=0; browsing=false; }
bool busy(){return state.load()!=Ready;}
bool poll() {
  State s=state.load();
  if(s==Ready) return false;
  if(s==Done || s==Fault) {
    state=Ready;
    note=s==Fault?"BLE scan failed":found.overflow?"24+ / list capped":found.used?"Scan complete":"No advertisements";
    Serial.printf("BLE %s count=%u\n",note,count());
    browsing=s==Done && found.used;
    cursor=0;
    return true;
  }
  if(millis()-since>12000) {
    state=Fault;
    esp_ble_gap_stop_scanning();
    return true;
  }
  if(cancel && s==Listening) {
    state=Stopping;
    if(esp_ble_gap_stop_scanning()!=ESP_OK) state=Fault;
    return true;
  }
  if(millis()-refreshed<500) return false;
  refreshed=millis();
  return true;
}
bool handle(Event e) {
  if(state!=Ready) { cancel=true; return false; }
  if(browsing) {
    if(e==Hold) browsing=false;
    else cursor=(cursor+1)%found.used;
  } else if(e==Tap) choice=(choice+1)%5;
  else if(choice==0) start();
  else if(choice==1) {
    if(found.used) { cursor=0; browsing=true; }
    else note="No scan in RAM";
  } else if(choice==2) storage(true);
  else if(choice==3) storage(false);
  else return true;
  return false;
}
void draw() {
  char s[36];
  if(state!=Ready) {
    line(0,"BLUETOOTH",true);
    line(2,cancel?"Stopping...":"Passive scan...");
    snprintf(s,sizeof s,"Devices %u / 24",count());
    line(3,s);
    line(5,"PRG stop");
  } else if(browsing) {
    auto& r=found.rows[cursor];
    snprintf(s,sizeof s,"%u/%u%s  %d dBm",cursor+1,found.used,found.overflow?"+":"",r.rssi);
    line(0,s,true);
    line(1,*r.name?r.name:"(no name)");
    auto* a=r.address;
    snprintf(s,sizeof s,"%02X:%02X:%02X:%02X:%02X:%02X",a[0],a[1],a[2],a[3],a[4],a[5]);
    line(2,s);
    snprintf(s,sizeof s,"Svc %.16s",*r.service?r.service:"not advertised");
    line(3,s);
    if(strlen(r.service)>16) line(4,r.service+16);
    line(5,"Tap next  Hold back");
  } else {
    line(0,note,true);
    const char* labels[]={"Start BLE scan","Browse","Save locally","Open saved","Back"};
    for(unsigned i=0;i<5;i++) line(i+1,labels[i],choice==i);
  }
}
} }
