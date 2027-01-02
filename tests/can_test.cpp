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
 // A 1 second estimated duration must never terminate a full command.
 fresh();a.sofa_slide_motion("can_start",true,"trip",1000);slot();
 for(int i=1;i<=35;i++){
  tick+=90;fresh();pid(1);slot();
  if(i%3==0)a.sofa_slide_motion("can_drive",true,"trip",1000);
  assert(std::string(a.sofa_motion_result().status)=="moving");
 }
 a.sofa_slide_motion("can_end",true,"wrong-id",1000);tick+=90;fresh();slot();
 assert(u.tx.back()==80);
 a.sofa_slide_motion("can_end",true,"trip",1000);tick+=90;fresh();slot();
 assert(u.tx.back()==63);tick+=30;pid(0);
 assert(std::string(a.sofa_motion_result().status)=="can_stopped");
 // A stopped receiver or owner loss must not be sustained by timed renewals.
 fresh();a.wardrobe_slide_motion("can_start",false,"lost",17000);slot();
 tick+=30;pid(2);a.wardrobe_slide_motion("can_drive",false,"lost",17000);
 for(int i=0;i<13;i++){tick+=90;fresh();a.wardrobe_slide_motion("renew",false,"lost",17000);slot();}
 tick+=29;fresh();slot();assert(std::string(a.wardrobe_motion_result().status)=="moving");
 tick++;a.wardrobe_slide_motion("can_drive",false,"lost",17000);slot();
 tick+=30;pid(0);assert(std::string(a.wardrobe_motion_result().status)=="lease_expired");
 for(bool missing:{true,false}){
  fresh();std::string id=missing?"missing":"stuck";
  a.wardrobe_slide_motion("can_start",true,id,18000);slot();
  for(int i=0;i<(missing?28:334);i++){
   tick+=90;fresh();pid(4);
   a.wardrobe_slide_motion(missing?"can_wait":"can_drive",true,id,18000);slot();
  }
  tick+=30;pid(0);
  puts(a.wardrobe_motion_result().status);
  assert(std::string(a.wardrobe_motion_result().status)==(missing?"can_not_started":"can_watchdog"));
 }
 fresh();a.bedroom_slide_motion("can_start",false,"manual",1000);slot();
 tick+=90;fresh();pid(8);a.bedroom_slide_motion("stop",false,"manual",1000);slot();
 tick+=30;pid(0);assert(std::string(a.bedroom_motion_result().status)=="stopped");
 fresh();a.sofa_slide_motion("start",true,"timed",300);slot();tick+=30;pid(1);
 tick+=280;fresh();slot();tick+=20;pid(0);
 assert(std::string(a.sofa_motion_result().status)=="duration_complete");
 puts("CAN FULL PASS");
}
