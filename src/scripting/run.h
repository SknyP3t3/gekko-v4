#pragma once
#include "program.h"
namespace script {
Program vm;
bool running=false;
uint32_t start=0,due=0;
int pc=0,budget=0,interval=0;
float value=0;
const char* state="No script running";
bool run(const char* text){
  Program next;
  if(running||!next.parse(text))return false;
  vm=next;running=true;start=due=millis();pc=0;budget=128;state="Running";return true;
}
void stop(const char*s){state=s;running=false;}
void tick(uint32_t now){
  if(!running)return;
  if(now-start>=120000)return stop("Timeout");
  if(int32_t(now-due)<0)return;
  if(pc>=vm.size)return stop("Completed");
  if(!budget--)return stop("Step limit");
  auto c=vm.code[pc++];
  switch(c.op){
    case Set: interval=c.arg;break;
    case Read: if(!sht::good)return stop("No SHT31 data");value=sht::temp;break;
    case If: if(value<=c.arg){while(pc<vm.size&&vm.code[pc++].op!=End){}}break;
    case End:break;
    case Alert: record("Temperature alert");break;
    case Send:Serial.printf("{\"version\":1,\"event\":\"temperature\",\"c\":%.2f}\n",value);break;
    case Wait:due=now+interval;break;
    case Repeat:pc=0;due=now+1000;break;
  }
}
}
