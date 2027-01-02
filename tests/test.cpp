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
 fresh();s.power.ignition_on=true;
 a.bedroom_slide_motion("start",false,"unsafe",20000);assert(std::string(a.bedroom_motion_result().status)=="refused"&&u.tx.empty());
 s.power.ignition_on=false;logs.clear();
 a.bedroom_slide_motion("start",false,"one",20000);
 slot();tick+=30;pid(8);tick+=60;slot();tick+=30;pid(8);
 tick+=60;slot(true);tick+=30;pid(8);tick+=60;slot();
 assert(logs.find("LIN_MUTE Wireless TP claimed")!=std::string::npos);tick+=30;pid(0);
 tick+=60;slot();tick+=30;pid(0);
 assert(std::string(a.bedroom_motion_result().status)=="motion_ended");
 assert((u.tx==std::vector<uint8_t>{19,19,19,63}));
 assert(logs.find("skipped_busy=1")!=std::string::npos&&logs.find("max_tx_gap_ms=180")!=std::string::npos);
 puts(logs.c_str()); logs.clear();fresh();
 a.wardrobe_slide_motion("start",true,"two",9000);slot();tick+=30;pid(4);
 tick+=60;slot();tick+=30;pid(4);a.wardrobe_slide_motion("stop",true,"two",9000);
 tick+=60;slot();tick+=30;pid(0);assert(std::string(a.wardrobe_motion_result().status)=="stopped");
 assert(logs.find("skipped_busy=0")!=std::string::npos);puts(logs.c_str());
 fresh();a.awning_motion("start",true,"three",60000);slot();tick+=30;pid(0,4);
 tick+=780;fresh();slot();tick+=30;pid(0);
 assert(std::string(a.awning_motion_result().status)=="lease_expired");assert(a.has_lease_expiry_report());
 pid(0,2);pid(0);
 fresh();a.sofa_slide_motion("start",true,"four",300);slot();tick+=30;pid(1);
 tick+=280;fresh();slot();tick+=20;pid(0);assert(std::string(a.sofa_motion_result().status)=="duration_complete");
 // Cross two baseline deadlines with active renewals and normal LIN input.
 esphome::precision_plex_lin::PrecisionPlexLinComponent c;
 c.set_uart_parent(&u);
 std::string snap;
 c.add_on_snapshot_callback([&](std::string data){snap=data;});
 tick=4900;fresh();logs.clear();a.bedroom_slide_motion("start",false,"long",25000);slot();

 for (int i=0;i<130;++i){
   tick+=30;fresh();pid(8);c.loop();
   if(i%2==0)a.bedroom_slide_motion("renew",false,"long",25000);
   tick+=60;slot();c.loop();
 }
 assert(logs.find("LIN_MUTE Wireless TP claimed")!=std::string::npos);assert(snap.find("moving")!=std::string::npos);
 a.bedroom_slide_motion("stop",false,"long",25000);tick+=90;slot();tick+=30;pid(0);c.loop();
 assert(logs.find("holds=125 skipped_busy=0")!=std::string::npos);
 assert(logs.find("LIN_TRACE")==std::string::npos && logs.find("LIN_DIAG")==std::string::npos);
 assert(logs.find("LIN_BEDROOM Leased retract armed")!=std::string::npos);
 assert(logs.find("LIN_BEDROOM TX 13 00")!=std::string::npos);
 assert(logs.find("LIN_BEDROOM TX 53 00")!=std::string::npos);
 assert(logs.find("LIN_BEDROOM TX 3F 00")!=std::string::npos);
 assert(logs.find("LIN_MUTE Wireless TP claim released")!=std::string::npos);
 assert(snap.find("stopped")!=std::string::npos);
 assert(logs.find("starts=6 first_hold_delay_ms=540")!=std::string::npos);
 for(bool out:{true,false}){
   fresh();u.tx.clear();logs.clear();
   const char* id=out?"out":"in";
   a.bedroom_slide_motion("start",out,id,20000);
   for(int i=0;i<7;++i){
     fresh();slot();assert(u.tx.size()==i+1);
     assert(u.tx.back()==(out?20:19)+(i==6?64:0));
     tick+=30;pid(i==6?(out?16:8):0);
     if(i%2==0)a.bedroom_slide_motion("renew",out,id,20000);
     tick+=60;
   }
   assert(logs.find("LIN_MUTE Wireless TP claimed")!=std::string::npos);assert(std::string(a.bedroom_motion_result().status)=="moving");
   a.bedroom_slide_motion("stop",out,id,20000);slot();assert(u.tx.back()==63);
   tick+=30;pid(0);assert(std::string(a.bedroom_motion_result().status)=="stopped");
   assert(logs.find("starts=6 first_hold_delay_ms=540")!=std::string::npos);
   assert(logs.find("mute_to_tx_us=0 ")!=std::string::npos);
   assert(logs.find("tx_to_hold_us=540000")!=std::string::npos);
   assert(logs.find("tx_to_active_us=570000")!=std::string::npos);
   puts(logs.c_str());
 }
 for(std::string reason:{"stopped","unsafe","duration_complete","no_motion","stale","opposite","lease_expired","missing"}){
   fresh();u.tx.clear();logs.clear();int duration=reason=="duration_complete"?180:20000;
   a.bedroom_slide_motion("start",true,reason,duration);slot();tick+=90;slot();
   if(reason=="stopped")a.bedroom_slide_motion("stop",true,reason,duration);
   if(reason=="unsafe")s.power.ignition_on=true;
   if(reason=="opposite")pid(8);
   if(reason=="stale")tick+=200;
   if(reason=="missing"){tick+=430;fresh();a.bedroom_slide_motion("renew",true,reason,duration);}
   if(reason=="no_motion"||reason=="lease_expired"){
     for(int j=2;j<=(reason=="lease_expired"?13:8);j++){tick+=90;fresh();if(j==4 && reason=="no_motion")a.bedroom_slide_motion("renew",true,reason,duration);slot();tick+=30;pid(reason=="lease_expired"?16:0);tick-=30;}
     if(reason=="no_motion")a.bedroom_slide_motion("renew",true,reason,duration);
     tick+=80;fresh();
   }else tick+=90;
   slot();assert(u.tx.back()==63);tick+=30;s.power.ignition_on=false;pid(0);
   auto expected=reason=="opposite"||reason=="stale"?"unsafe":(reason=="missing"||reason=="duration_complete")?"no_motion":reason;
   fprintf(stderr,"%s -> %s\n",reason.c_str(),a.bedroom_motion_result().status);
   assert(std::string(a.bedroom_motion_result().status)==expected);
 }
 for(std::string id:{"cancel","ignition","timeout","queue","wrap","conflict"}){
   logs.clear();u.tx.clear();
   if(id=="wrap")tick=4294930;
   fresh();a.bedroom_slide_motion("start",true,id,28000);
   tick+=40;
   if(id=="cancel")a.bedroom_slide_motion("stop",true,id,28000);
   if(id=="ignition")s.power.ignition_on=true;
   if(id=="conflict")pid(4);
   tick+=90;fresh();
   if(id=="timeout"){tick+=270;fresh();}
   slot(id=="queue");
   if(id=="queue"){assert(u.tx.empty());tick+=90;fresh();slot();}
   if(id=="queue"||id=="wrap"){
     assert((u.tx==std::vector<uint8_t>{20}));
     a.bedroom_slide_motion("stop",true,id,28000);tick+=90;fresh();slot();tick+=30;pid(0);
     assert(u.tx.back()==63);
     assert(logs.find(id=="queue"?"mute_to_tx_us=220000":"mute_to_tx_us=130000")!=std::string::npos);
     if(id=="queue")assert(logs.find("queued=1 pre_tx_pid5e=1")!=std::string::npos);
   }else{
     assert(u.tx.empty());
     assert(std::string(a.bedroom_motion_result().status)==(id=="timeout"?"not_sent":id=="cancel"?"canceled":"refused"));
     assert(logs.find("tx_started=0")!=std::string::npos);
   }
   assert(logs.find("Wireless TP claim released")!=std::string::npos);
   s.power.ignition_on=false;pid(0);
   fprintf(stderr,"settle test %s passed\n",id.c_str());
 }
 puts("PASS");
}
