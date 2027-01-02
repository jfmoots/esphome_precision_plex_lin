#include "precision_plex_lin.h"
#include <cassert>
int main() {
  auto &trace = precision_plex::global_analyzer().hvac_trace();
  precision_plex::Frame f{};
  f.pid=0x37; f.len=8; f.bytes[3]=1;
  for(int i=0;i<50;i++) trace.observe(f,i);
  assert(trace.dropped()==0);
  for(int i=1;i<=16;i++){ f.bytes[4]=i; trace.observe(f,i); }
  assert(trace.dropped()==1);
  trace.drain();
  f.bytes[4]=17; trace.observe(f,60);
  assert(trace.dropped()==1);
}
