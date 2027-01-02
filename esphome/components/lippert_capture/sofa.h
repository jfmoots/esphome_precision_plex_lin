#pragma once
#include "dtc_reader.h"
#include <cstdio>
#include <cmath>

namespace esphome::lippert_capture {
struct Slide {
  Slide(const char *label, uint8_t suffix) : name(label), reader(suffix) {}
  const char *name;
  DtcReader reader;
  PidList target;
  uint32_t network{}, status{}, conflict{}, began{}, completed{}, voltage_at{}, polled{};
  unsigned address{}, flags{}, state{}, message{}, previous{}, elapsed{}, voltage_raw{};
  bool ambiguous{}, timing{}, pending{};
  char history[224]{}, staging[224]{};
  unsigned used{};
  // Independent observer. No CAN writes or changes to drive control.
  uint32_t cycle{}, ended{}, observed_ms{};
  unsigned direction{}, risks{};
  bool observing{}, post_seen{}, checkpoint_blocked{};
  void travel(char *out,size_t len,uint32_t now) {
    if (!online(now)) { if (ended) checkpoint_blocked=true; observing=false; risks|=8; snprintf(out,len,"offline"); return; }
    const char *phase=observing?"run":state?"unknown":!ended?"idle":now-ended<2200?"wait":post_seen?"done":"gap";
    snprintf(out,len,"%s %lu %u %lu %lu %u",phase,(unsigned long)cycle,direction,
             (unsigned long)began,(unsigned long)(observing?now-began:observed_ms),risks);
  }
  uint8_t permissions{};
  static constexpr unsigned extra_ids[]={119,44,13,14,154,158,184,210,260};
  uint64_t values[9]{};
  uint32_t updated[9]{}, sent{};
  unsigned cursor{}, expected{};
  bool fresh(unsigned i,uint32_t now) const {
    return online(now) && updated[i] && now-updated[i]<150000;
  }
  unsigned next_pid(uint32_t now) const {
    return !polled || now-polled>=30000 ? 43 : extra_ids[cursor];
  }
  void requested(unsigned pid,uint32_t now) {
    if (pid==43) polled=now;
    else cursor=(cursor+1)%9;
    expected=pid;
    sent=now;
  }
  bool accept_extra(const uint8_t *data,unsigned len,uint32_t now) {
    if (!expected || !online(now) || now-sent>2000 || len<3 || len>8 ||
        PidList::word(data)!=expected) return false;
    for (unsigned i=0;i<9;i++) {
      if (expected!=extra_ids[i]) continue;
      uint64_t v=0;
      for(unsigned j=2;j<len;j++) v=(v<<8)|data[j];
      if ((expected==154 && len!=8) || (expected==44 && len>6)) return false;
      values[i]=v;
      updated[i]=now;
      expected=0;
      return true;
    }
    return false;
  }
  void describe(unsigned i,uint32_t now,char *out,size_t len) const {
    if (!fresh(i,now)) { snprintf(out,len,"Unavailable"); return; }
    const unsigned long long v=values[i];
    if (i==4) {
      unsigned y=v>>40,mo=(v>>32)&255,d=(v>>24)&255,h=(v>>16)&255,m=(v>>8)&255,s=v&255;
      if (mo && mo<=12 && d && d<=31 && h<24 && m<60 && s<60) {
        snprintf(out,len,"%04u-%02u-%02u %02u:%02u:%02u",2000+y,mo,d,h,m,s); return;
      }
    }
    if (i==4 || i==5) snprintf(out,len,"0x%012llX",v);
    else snprintf(out,len,"%llu",v);
  }
  bool online(uint32_t now) const {
    return !ambiguous && network && now-network<3000 && status && now-status<3000 &&
           target.identity && now-target.identity<3000;
  }
  const char *drive(uint32_t now) const {
    if (!online(now)) return ambiguous ? "Ambiguous" : "Offline";
    switch (state) {
      case 0:return "Stopped";
      case 2:return "Retracting";
      case 3:return "Extending";
      case 8:return "Homing";
      default:return "Unknown";
    }
  }
  void monitor(uint32_t id,const uint8_t *p,unsigned len,uint32_t now) {
    const unsigned src=id&255;
    if (!src || src==255) return;
    if (id<256 && len==8) {
      if (std::memcmp(p+2,reader.mac,6)) {
        if (src==address) {
          checkpoint_blocked=true;
          network=status=target.identity=target.idle=reader.mac_seen=0;
          timing=false;
          reader.active=false;
        }
        return;
      }
      if (src!=address && network && now-network<3000) {
        checkpoint_blocked=true;
        ambiguous=true;
        conflict=now;
        reader.active=false;
        return;
      }
      if (ambiguous && now-conflict<5000) return;
      ambiguous=false;
      if (src!=address || !network || now-network>=3000) {
        reader.active=false;
        timing=false;
        status=target.identity=target.idle=voltage_at=0;
        polled=cursor=expected=0;
        std::memset(updated,0,sizeof(updated));
        address=src;
        reader.address=src;
        pending=true;
      }
      if ((flags&3)!=(p[0]&3)) pending=true;
      if (observing || (ended && now-ended<2200)) {
        risks|=p[0]&1;
        if (ended && now-ended>=500) post_seen=true;
      }
      if (p[0]&1) checkpoint_blocked=true;
      flags=p[0];
      network=now;
      reader.observe(p,len,now);
    }
    if (src!=address || ambiguous || !network || now-network>=3000) return;
    target.observe((id&0x700)|0x27,p,len,now);
    if ((id>>8)!=3 || len!=6) return;
    const unsigned next=p[0]&15;
    if (!status || now-status>=3000) timing=false;
    else if (!state && (next==2 || next==3)) { began=now; timing=true; }
    else if (next!=state) {
      if (timing && !next) { elapsed=now-began; previous=state; }
      timing=false;
    }
    if (observing && (!timing && (next || !status || now-status>=3000))) {
      observing=false; risks|=8; ended=0;
    }
    if (timing && !state && (next==2 || next==3)) {
      ++cycle; direction=next; observing=true; ended=0; post_seen=false;
      risks=(flags&1) | ((permissions&32)?2:0);
    }
    if (observing || (ended && now-ended<2200)) {
      if (p[0]&32) risks|=2;
      if (p[4] || p[5]) risks|=4;
      if (!online(now)) risks|=8;
      if (observing && !next) { ended=now; observed_ms=now-began; observing=false; }
    }
    if (next || (p[0]&32) || p[4] || p[5]) checkpoint_blocked=true;
    if (ended==now && ended && !risks && !next) checkpoint_blocked=false;
    permissions=p[0]&0xE0;
    state=next;
    message=PidList::word(p+4);
    status=now;
  }
  void append(const uint8_t *p) {
    const unsigned code=PidList::word(p);
    if (!code || !p[2] || used>=sizeof(staging)-1) return;
    const int n=std::snprintf(staging+used,sizeof(staging)-used,"%s%u:%u%s",used?", ":"",code,
                              unsigned(p[2]&127),p[2]&128?"*":"");
    if (n>0) used+=unsigned(n);
    if (used>=sizeof(staging)) std::strcpy(staging+sizeof(staging)-5," ...");
  }
  void record(DtcReader::Result r,const DtcReader &reader,const uint8_t *p,uint32_t now) {
    if (r==DtcReader::COUNT) { used=0; staging[0]=0; }
    else if (r==DtcReader::PAGE) {
      append(p+2);
      if (reader.page*2<=reader.count) append(p+5);
    } else return;
    if (!reader.active) {
      std::strcpy(history,used?staging:"None");
      completed=now;
      pending=false;
    }
  }
};
}
