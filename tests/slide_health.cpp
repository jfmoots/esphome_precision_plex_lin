#include "sofa.h"
#include <cassert>
using namespace esphome::lippert_capture;
int main(){
Slide s("Test",44);
uint8_t net[]={2,19,0,0,0,17,17,44},type[]={0,80,39,33,0,0,1,0},status[]={0xc0,255,255,255,0,0};
auto report=[&](unsigned t){s.monitor(39,net,8,t);s.monitor(551,type,8,t);s.monitor(807,status,6,t);};
report(100);
assert(s.permissions==192 && s.reader.ready(100,s.target));
unsigned n=100;
for(unsigned i=0;i<9;i++){
 for(int j=0;j<5;j++){n+=1000;report(n);}
 if(s.next_pid(n)==43)s.requested(43,n);
 unsigned pid=s.next_pid(n);assert(pid==s.extra_ids[i]);
 uint8_t reply[]={uint8_t(pid>>8),uint8_t(pid),26,1,2,3,4,5};
 s.requested(pid,n);
 assert(!s.accept_extra(reply,2,n));
 assert(s.accept_extra(reply,i==1?6:8,n));
 assert(s.fresh(i,n));assert(!s.accept_extra(reply,8,n));
}
char buf[64];s.describe(4,n,buf,sizeof(buf));assert(!strcmp(buf,"2026-01-02 03:04:05"));
status[0]=0xE0;report(n+1);assert((s.permissions&32)&&!s.reader.ready(n+1,s.target));
assert(!s.fresh(4,n+5000));report(n+5000);assert(!s.fresh(4,n+5000));
}
