#include "checkpoint.h"
#include <cassert>
#include <initializer_list>
using namespace esphome::lippert_capture;

static void online(Slide &s,uint32_t now,uint64_t clock) {
  s.status=s.network=s.target.identity=now;
  s.values[0]=clock; s.updated[0]=now;
}
int main() {
  for (auto id : {44,49,241}) for (auto dir : {2,3}) {
    Slide a("test",id);
    online(a,50000,650000);
    a.cycle=8; a.began=20000; a.direction=dir; a.observed_ms=27000;
    a.ended=47000; a.post_seen=true;
    Checkpoint initial;
    assert(initial.observe(a,50000));
    assert(!initial.observe(a,50010));
    assert(!initial.saved.shutdown_clock);
    TripRecord r=initial.shutdown(a,50020);
    assert(r.shutdown_clock==650020);
    for (int failure=0;failure<10;++failure) {
      Slide s("test",failure==1?12:id);
      Checkpoint c;
      c.load(s,r,failure!=2,13);
      online(s,4000,failure==3?4500:failure==4?780020:656020);
      if (failure==5) s.permissions=32;
      if (failure==6) s.flags=1;
      if (failure==7) s.state=dir;
      if (failure==8) s.message=1;
      if (failure==9) s.checkpoint_blocked=true;
      c.observe(s,4000);
      assert(c.resumed==(failure==0));
      if (failure) continue;
      assert(s.cycle==8 && !s.ended && !s.timing && !s.observing);
      char raw[96];s.travel(raw,sizeof(raw),4000);
      assert(strncmp(raw,"idle 8 ",7)==0);
      c.describe(s,raw,sizeof(raw));
      assert(strncmp(raw,"resume 13 done 8 ",17)==0);
      assert(c.shutdown(s,4100).shutdown_clock==656120);
      s.state=dir; c.observe(s,4150);
      assert(!c.resumed && !c.shutdown(s,4150).shutdown_clock);
    }
    auto next=[]() -> uint32_t { return 71; };
    Slide idle("idle",id);
    Stationary live{};
    online(idle,1000,21000);
    live.observe(idle,1000,next);
    assert(!live.epoch);
    online(idle,3600,23600);
    live.observe(idle,3600,next);
    assert(live.epoch==71 && !idle.cycle && !idle.ended);
    auto saved=live.shutdown(idle,3650);
    assert(saved.clock==23650);
    OtaSnapshot ota{};
    ota.started=3650;
    ota.active=true;
    ota.anchors[0]=saved;
    assert(!ota.usable(12650));
    ota.completed=true;
    assert(ota.usable(12650) && !ota.usable(18650));
    assert(!live.shutdown(idle,12650).epoch);
    Slide restored("restored",id);
    Stationary resumed{};
    resumed.prior=ota.anchors[0];
    online(restored,4000,23650+9000+4000);
    resumed.observe(restored,4000,next);
    online(restored,7000,23650+9000+7000);
    resumed.observe(restored,7000,[]() -> uint32_t {return 85;});
    assert(resumed.epoch==71);
    ota={};
    assert(!ota.usable(12650));
    for (int failure=0;failure<5;failure++) {
      Stationary after{};
      after.prior=saved;
      Slide b("idle",id);
      if (failure==1) after.prior.mac[0]^=1;
      if (failure==2) after.prior={};
      uint64_t start=failure==3 ? 1000 : (failure==4 ? 80000 : 26000);
      online(b,1000,start);
      after.observe(b,1000,next);
      online(b,3600,start+2600);
      after.observe(b,3600,[]() -> uint32_t {return 80;});
      assert(after.epoch==(failure ? 80 : 71));
      b.state=dir;
      after.observe(b,3650,next);
      assert(!after.epoch && !after.shutdown(b,3650).clock);
    }
    idle.flags=1;
    live.observe(idle,3700,next);
    assert(!live.epoch);
    a.risks=8;assert(!initial.shutdown(a,50100).shutdown_clock);
    a.risks=0;a.observing=true;assert(!initial.shutdown(a,50100).shutdown_clock);
  }
}
