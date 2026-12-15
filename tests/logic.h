#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
enum State {WAITING,NORMAL,COOLING,OVERHEAT,SENSOR_FAULT,CAN_TIMEOUT};
struct Frame {uint8_t data[3];};
const char* stateName(State s){switch(s){case NORMAL:return "NORMAL";case COOLING:return "COOLING";case OVERHEAT:return "OVERHEAT";case SENSOR_FAULT:return "SENSOR_FAULT";case CAN_TIMEOUT:return "CAN_TIMEOUT";default:return "WAITING";}}
int16_t temp10(const Frame &f){uint16_t x=(uint16_t)f.data[0]|((uint16_t)f.data[1]<<8);return (int16_t)x;}
bool parseFrame(const char* s,Frame &f){
  unsigned id,dlc,a,b,c;char extra;
  if(sscanf(s,"%x %u %x %x %x %c",&id,&dlc,&a,&b,&c,&extra)!=5)return false;
  if(id!=0x100||dlc!=3||a>255||b>255||c>1)return false;
  f.data[0]=a;f.data[1]=b;f.data[2]=c;return true;
}
struct Control{
  bool fan=true;State state=WAITING;uint32_t lastRx=0;
  void begin(uint32_t now){fan=true;state=WAITING;lastRx=now;}
  void receive(const Frame& f,uint32_t now){lastRx=now;int16_t q=temp10(f);
    if(!f.data[2]||q<-400||q>850){fan=true;state=SENSOR_FAULT;return;}
    if(q>=400){fan=true;state=OVERHEAT;return;}
    if(q>=300)fan=true;else if(q<=280)fan=false;
    state=fan?COOLING:NORMAL;
  }
  void tick(uint32_t now){if(uint32_t(now-lastRx)>3000u){fan=true;state=CAN_TIMEOUT;}}
};
