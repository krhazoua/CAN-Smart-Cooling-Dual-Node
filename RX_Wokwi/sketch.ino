#include <SoftwareSerial.h>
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
// Node RX. Real UART when wired; manual/replayed input for two Wokwi browser tabs.
SoftwareSerial link(10,11); // RX D10, TX unused
const byte GREEN=5,YELLOW=6,RED=7,FAN=9;
Control control;Frame held;bool holding=false;
uint32_t lastReplay=0;State reported=WAITING;
char usb[64],wirebuf[64];byte usbLen=0,wireLen=0;bool usbDrop=false,wireDrop=false;
void outputs(){
  digitalWrite(GREEN,control.state==NORMAL);digitalWrite(YELLOW,control.state==COOLING);
  digitalWrite(RED,control.state!=NORMAL&&control.state!=COOLING);digitalWrite(FAN,control.fan);
  if(reported!=control.state){reported=control.state;Serial.print(F("EVENT "));Serial.print(stateName(reported));Serial.print(F(" FAN="));Serial.println(control.fan?F("ON"):F("OFF"));}
}
void receiveFrame(const Frame &f,const char* source){
  control.receive(f,millis());outputs();
  Serial.print(source);Serial.print(F(" TEMP="));if(control.state==SENSOR_FAULT)Serial.print(F("INVALID"));else Serial.print(temp10(f)/10.0,1);
  Serial.print(F(" STATE="));Serial.print(stateName(control.state));Serial.print(F(" FAN="));Serial.println(control.fan?F("ON"):F("OFF"));
  Serial.print(F("SIM {\"id\":\"0x100\",\"dlc\":3,\"data\":["));Serial.print(f.data[0]);Serial.print(',');Serial.print(f.data[1]);Serial.print(',');Serial.print(f.data[2]);Serial.print(F("],\"fan\":"));Serial.print(control.fan?F("true"):F("false"));Serial.println('}');
}
void command(char* s,bool physical){
  if(!physical&&strcmp(s,"STOP")==0){holding=false;Serial.println(F("REPLAY OFF | wait >3 s without a frame"));return;}
  bool hold=!physical&&strncmp(s,"HOLD ",5)==0;bool once=strncmp(s,"FRAME ",6)==0;
  Frame f;if((!hold&&!once)||!parseFrame(s+(hold?5:6),f)){Serial.println(F("REJECTED | use HOLD/FRAME 100 3 XX XX XX or STOP"));return;}
  holding=hold;if(hold){held=f;lastReplay=millis();}
  receiveFrame(f,physical?"UART":hold?"MANUAL-HOLD":"MANUAL-FRAME");
}
void poll(Stream &s,char* buf,byte &len,bool &drop,bool physical){
  while(s.available()) {char c=(char)s.read();if(c=='\r')continue;
    if(c=='\n'){if(!drop&&len){buf[len]=0;command(buf,physical);}len=0;drop=false;}
    else if(!drop){if(len<63)buf[len++]=c;else{len=0;drop=true;}}
  }
}
void setup(){Serial.begin(9600);link.begin(9600);pinMode(GREEN,OUTPUT);pinMode(YELLOW,OUTPUT);pinMode(RED,OUTPUT);pinMode(FAN,OUTPUT);
  control.begin(millis());outputs();Serial.println(F("RX READY | HOLD 100 3 FA 00 01 | STOP | FRAME = one-shot"));}
void loop(){poll(link,wirebuf,wireLen,wireDrop,true);poll(Serial,usb,usbLen,usbDrop,false);
  uint32_t now=millis();if(holding&&uint32_t(now-lastReplay)>=1000){lastReplay=now;receiveFrame(held,"REPLAY");}
  control.tick(millis());outputs();}
