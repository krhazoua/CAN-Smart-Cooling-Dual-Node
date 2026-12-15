#include "logic.h"
#include <cassert>
#include <iostream>
int main(){Frame f;Control c;c.begin(0);int n=0;
auto test=[&](bool ok){assert(ok);++n;};
auto receive=[&](const char* s,uint32_t t){assert(parseFrame(s,f));c.receive(f,t);};
receive("100 3 FA 00 01",0);test(c.state==NORMAL&&!c.fan);
receive("100 3 26 01 01",1000);test(c.state==NORMAL&&!c.fan);
receive("100 3 4A 01 01",2000);test(c.state==COOLING&&c.fan);
receive("100 3 27 01 01",3000);test(c.state==COOLING&&c.fan);
receive("100 3 18 01 01",4000);test(c.state==NORMAL&&!c.fan);
receive("100 3 90 01 01",5000);test(c.state==OVERHEAT&&c.fan);
receive("100 3 00 00 00",6000);test(c.state==SENSOR_FAULT&&c.fan);
c.tick(9000);test(c.state==SENSOR_FAULT);c.tick(9001);test(c.state==CAN_TIMEOUT&&c.fan);
receive("100 3 FA 00 01",9100);test(c.state==NORMAL&&!c.fan);
receive("100 3 9C FF 01",10000);test(temp10(f)==-100&&c.state==NORMAL);
test(!parseFrame("101 3 FA 00 01",f));test(!parseFrame("100 8 FA 00 01",f));test(!parseFrame("100 3 FA 00 02",f));test(!parseFrame("100 3 100 00 01",f));test(!parseFrame("100 3 FA 00 01 extra",f));
std::cout<<n<<"/"<<n<<" tests passed\n";}
