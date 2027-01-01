#include <initializer_list>
#include "sofa.h"
#include <cassert>
using namespace esphome::lippert_capture;
int main(){
for (unsigned dir:{2U,3U}) {
Slide s("Test",44);
uint8_t net[]={2,19,0,0,0,17,17,44},type[]={0,80,39,33,0,0,1,0},status[]={0xc0,255,255,255,0,0};
char buf[96];
auto step=[&](unsigned t,const char*phase){
s.monitor(39,net,8,t);s.monitor(551,type,8,t);s.monitor(807,status,6,t);s.travel(buf,sizeof(buf),t);
assert(!strncmp(buf,phase,strlen(phase)));};
step(100,"idle");
status[0]=192+dir;
step(300,"run");
for(unsigned t=1300;t<=25300;t+=1000) step(t,"run");
status[0]=192;step(26300,"wait");step(27300,"wait");step(28600,"done");
assert(s.observed_ms==26000 && s.direction==dir && !s.risks);
status[0]=192+dir;step(29000,"run");net[0]=3;step(30000,"run");
net[0]=2;status[0]=224;step(31000,"wait");status[0]=192;step(32000,"wait");step(33500,"done");assert(s.risks==3);
s.travel(buf,sizeof(buf),38000);assert(!strcmp(buf,"offline"));
}}
