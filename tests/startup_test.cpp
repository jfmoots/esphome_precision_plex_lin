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
  for(int i=0;i<8;i++){if(i==4)a.sofa_slide_motion("renew",true,"miss",30000);tick+=90;fresh();slot();tick+=38;pid(0);tick-=38;}
  tick+=79;fresh();a.process(&u);assert(u.tx.size()==9);
  tick+=1;fresh();slot();tick+=20;pid(0);
  auto miss=std::string(a.startup_report(1,true));puts(miss.c_str());
  assert(miss.find("1 Extend no_motion 540 -1 -1 -999999 6 3 1 ")==0);
  assert(u.tx==std::vector<uint8_t>({16,16,16,16,16,16,80,80,80,63}));
  tick+=200;fresh();a.sofa_slide_motion("start",true,"second",30000);slot();
  for(int i=0;i<6;i++){tick+=90;fresh();slot();}tick+=38;pid(1);
  a.sofa_slide_motion("stop",true,"second",30000);tick+=52;slot();tick+=30;pid(0);
  puts(a.startup_report(1,false));
  assert(std::string(a.startup_report(1,false)).find("2 Extend stopped 540 578 128 222 6 1 1 ")==0);
  assert(miss==a.startup_report(1,true));
  tick+=100;fresh();a.bedroom_slide_motion("start",false,"bed",26000);
  for(int i=0;i<7;i++){if(i)tick+=90;fresh();slot();}
  tick+=38;pid(8);a.bedroom_slide_motion("stop",false,"bed",26000);
  tick+=52;slot();tick+=30;pid(0);
  puts(a.startup_report(0,false));
  assert(std::string(a.startup_report(0,false)).find("1 Retract stopped 540 578 128 222 6 1 0 ")==0);
  // PID32 appears in RELEASE, before the release slot. Keep the timeout.
  tick+=500;fresh();a.wardrobe_slide_motion("start",true,"late",18000);slot();
  for(int i=0;i<5;i++){tick+=90;fresh();slot();}
  a.wardrobe_slide_motion("renew",true,"late",18000);tick+=180;fresh();slot();tick+=170;fresh();a.process(&u);
  tick+=10;pid(4);tick+=20;slot();tick+=30;pid(0);
  puts(a.startup_report(2,false));
  assert(std::string(a.startup_report(2,false)).find("1 Extend no_motion 630 810 360 -10 6 1 1 1 ")==0);
  assert(miss==a.startup_report(1,true));
  // Cancellation without a start must not reuse the preceding attempt timestamps.
  tick+=500;fresh();a.wardrobe_slide_motion("start",true,"cancel",18000);
  a.wardrobe_slide_motion("stop",true,"cancel",18000);
  puts(a.startup_report(2,false));
  assert(std::string(a.startup_report(2,false)).find("2 Extend canceled -1 -1 -1 -999999 0 0 1 ")==0);
  // The same preamble applies to both directions on every slide.
  for (int slide=0; slide<3; ++slide) {
    for (bool extend : {false,true}) {
      const uint8_t extend_codes[] = {18,16,20};
      const uint8_t start = extend_codes[slide] - (extend ? 0 : 1);
      const uint8_t out[] = {4,1,16}, in[] = {2,0,8};
      auto command = [&](const char *op) {
        if (slide==0) a.wardrobe_slide_motion(op,extend,std::to_string(start),18000);
        if (slide==1) a.sofa_slide_motion(op,extend,std::to_string(start),18000);
        if (slide==2) a.bedroom_slide_motion(op,extend,std::to_string(start),18000);
      };
      tick+=500; fresh(); u.tx.clear(); command("start"); slot();
      for(int i=1;i<=6;i++){tick+=90;fresh();pid(extend ? out[slide] : in[slide], slide==1 && !extend ? 128 : 0);slot();}
      command("stop"); tick+=90;fresh();slot();tick+=30;pid(0);
      assert((u.tx==std::vector<uint8_t>{start,start,start,start,start,start,
                                       uint8_t(start|0x40),63}));
    }
  }
  puts("STARTUP PASS");
}
