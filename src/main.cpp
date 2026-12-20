#include "core/runtime.h"
#include "services.h"
#include "display/menu.h"

void setup(){initBoard();}
void loop(){
  static unsigned step=0;
  static uint32_t at=0;
  uint32_t now=millis();
  Event e=key.poll(!digitalRead(0),now);
  if(step<6){
    if(e==Hold){safe=true;gekko.cancel();}
    if(gekko.visible() && gekko.tick(oled,address,now))return;
    if(int32_t(now-at)<0){yield();return;}
    switch(step++){
      case 0: stage("Hardware / USB",20); break;
      case 1: if(!safe)probe(); stage("Peripheral check",40); break;
#ifdef GEKKO_TALK
      case 2: if(!safe)listen(); stage(safe?"Radio skipped":"915 MHz radio",60); break;
      case 3: stage("Battery ADC off",75); break;
#elif defined(GEKKO_CORE)
      case 2: if(!safe)listen(); stage("LoRa disabled",60); break;
      case 3: stage("Battery ADC off",75); break;
#else
      case 2: if(!safe)listen(); stage(safe?"Radio skipped":"Radio check",60); break;
      case 3: if(!safe)samplePower(); stage("Power diagnostics",75); break;
#endif
      case 4: integrity(); stage(verified?"Image checked":"Image failure",90); break;
      case 5:
#ifdef GEKKO_CORE
        stage(safe?"SAFE / USB only":"CORE READY",100);
#else
        stage(safe?"SAFE / USB only":rx::result?"RADIO ERROR":"READY",100);
#endif
        break;
    }
    at=millis()+(bootMs?240:0);
    return;
  }
  esp_task_wdt_reset();
  if(step==6){
    if(int32_t(now-at)<0)return;
    ++step;
  }
  if(!safe)service(now);
  dispatch(e,now);
  terminal();
  vTaskDelay(1);
}
