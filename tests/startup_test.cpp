#include "precision_plex_lin.h"
using namespace precision_plex;
auto &a=global_analyzer();
esphome::uart::UARTComponent u;
auto &s=coach_state();
void fresh(){s.outputs.valid=s.power.valid=true;s.outputs.last_seen_ms=s.power.last_seen_ms=tick;}
void slot(bool busy=false){u.rx={0,85,94};if(busy)u.rx.insert(u.rx.end(),{63,0,98});a.process(&u);}
void pid(uint8_t bits,uint8_t aw=0){
 u.rx={0,85,50,0,aw,bits,0,0,0,0,0,uint8_t(205-bits-aw)};a.process(&u);
}
int main(){
  assert(std::string(a.startup_report(1,false))=="waiting");
  fresh();a.sofa_slide_motion("start",true,"miss",30000);slot();
  assert(a.startup_report(1,false)==nullptr);
  for(int i=0;i<3;i++){tick+=90;fresh();slot();tick+=38;pid(0);tick-=38;}
  tick+=79;fresh();a.process(&u);assert(u.tx.size()==4);
  tick+=1;fresh();slot();tick+=20;pid(0);
  auto miss=std::string(a.startup_report(1,true));puts(miss.c_str());
  assert(miss.find("1 Extend no_motion 90 -1 -1 -999999 1 3 1 ")==0);
  assert(u.tx==std::vector<uint8_t>({16,80,80,80,63}));
  tick+=200;fresh();a.sofa_slide_motion("start",true,"second",30000);slot();
  tick+=90;fresh();slot();tick+=38;pid(1);
  a.sofa_slide_motion("stop",true,"second",30000);tick+=52;slot();tick+=30;pid(0);
  puts(a.startup_report(1,false));
  assert(std::string(a.startup_report(1,false)).find("2 Extend stopped 90 128 128 222 1 1 1 ")==0);
  assert(miss==a.startup_report(1,true));
  tick+=100;fresh();a.bedroom_slide_motion("start",false,"bed",26000);
  for(int i=0;i<7;i++){if(i)tick+=90;fresh();slot();}
  tick+=38;pid(8);a.bedroom_slide_motion("stop",false,"bed",26000);
  tick+=52;slot();tick+=30;pid(0);
  puts(a.startup_report(0,false));
  assert(std::string(a.startup_report(0,false)).find("1 Retract stopped 540 578 128 222 6 1 0 ")==0);
  // PID32 appears in RELEASE, before the release slot. Keep the timeout.
  tick+=500;fresh();a.wardrobe_slide_motion("start",true,"late",18000);slot();
  tick+=180;fresh();slot();tick+=170;fresh();a.process(&u);
  tick+=10;pid(4);tick+=20;slot();tick+=30;pid(0);
  puts(a.startup_report(2,false));
  assert(std::string(a.startup_report(2,false)).find("1 Extend no_motion 180 360 360 -10 1 1 1 1 ")==0);
  assert(miss==a.startup_report(1,true));
  // Cancellation without a start must not reuse the preceding attempt timestamps.
  tick+=500;fresh();a.wardrobe_slide_motion("start",true,"cancel",18000);
  a.wardrobe_slide_motion("stop",true,"cancel",18000);
  puts(a.startup_report(2,false));
  assert(std::string(a.startup_report(2,false)).find("2 Extend canceled -1 -1 -1 -999999 0 0 1 ")==0);
  puts("STARTUP PASS");
}
