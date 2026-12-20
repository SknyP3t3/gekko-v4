#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
namespace script {
enum Op{Set,Read,If,Alert,End,Send,Wait,Repeat};
struct Code{Op op;int arg;};
struct Program{
  Code code[16];
  int size=0;
  static bool number(const char*s,int&out){
    if(!*s||strlen(s)>5)return false;
    for(const char*p=s;*p;p++)if(*p<'0'||*p>'9')return false;
    out=atoi(s);return out<=60000;
  }
  bool parse(const char* source){
    if(!source||!*source||strlen(source)>240)return false;
    char buf[241];strcpy(buf,source);
    size=0;bool nested=false,read=false,delaySet=false;
    for(char*p=buf;p;){
      if(size==16)return false;
      char*next=strchr(p,';');if(next)*next++=0;
      Code c{};
      if(!strncmp(p,"SET interval ",13)&&number(p+13,c.arg)&&c.arg>=100){c.op=Set;delaySet=true;}
      else if(!strcmp(p,"READ sensor.temperature")&&!nested){c.op=Read;read=true;}
      else if(read&&!nested&&!strncmp(p,"IF temperature > ",17)&&number(p+17,c.arg)&&c.arg<=125){c.op=If;nested=true;}
      else if(!strcmp(p,"END")&&nested){nested=false;c.op=End;}
      else if(!strcmp(p,"ALERT")&&read)c.op=Alert;
      else if(!strcmp(p,"SEND telemetry")&&read)c.op=Send;
      else if(!strcmp(p,"WAIT interval")&&delaySet)c.op=Wait;
      else if(!strcmp(p,"REPEAT")&&!next&&!nested&&size)c.op=Repeat;
      else return false;
      code[size++]=c;p=next;
    }
    return !nested&&read;
  }
};
}
