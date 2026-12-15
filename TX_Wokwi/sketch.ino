// CAN Smart Cooling 4.0 - Node TX. CAN payload transported over UART, NOT CAN physical layer.
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include <SoftwareSerial.h>
#include <math.h>
Adafruit_BMP085 bmp;
SoftwareSerial link(10,11); // RX unused, TX D11
const byte LOSS=2, INVALID=3, TX_LED=5;
bool sensorReady=false;
unsigned long lastTx=0, pulse=0;
void setup(){
  Serial.begin(9600); link.begin(9600); Wire.begin();
  pinMode(LOSS,INPUT_PULLUP); pinMode(INVALID,INPUT_PULLUP); pinMode(TX_LED,OUTPUT);
  sensorReady=bmp.begin(); lastTx=millis()-1000UL;
  Serial.println(F("TX READY | BMP180 | copy HOLD line to RX monitor"));
}
void loop(){
  unsigned long now=millis();
  if(now-pulse>=100) digitalWrite(TX_LED,LOW);
  if(now-lastTx<1000) return;
  lastTx=now;
  if(digitalRead(LOSS)==LOW){Serial.println(F("TX PAUSED | enter STOP on RX"));return;}
  float t=(sensorReady && digitalRead(INVALID)==HIGH)?bmp.readTemperature():NAN;
  bool valid=isfinite(t)&&t>=-40&&t<=85;
  int16_t q=valid?(int16_t)lroundf(t*10):0;
  uint16_t raw=(uint16_t)q;
  char body[32]; snprintf(body,sizeof(body),"100 3 %02X %02X %02X",(unsigned)(raw&255),(unsigned)(raw>>8),(unsigned)valid);
  link.print(F("FRAME "));link.println(body);
  Serial.print(F("TEMP="));if(valid)Serial.print(q/10.0,1);else Serial.print(F("INVALID"));
  Serial.print(F(" | HOLD "));Serial.println(body);
  digitalWrite(TX_LED,HIGH);pulse=millis();
}
