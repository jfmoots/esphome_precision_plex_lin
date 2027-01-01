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
          network=status=target.identity=target.idle=reader.mac_seen=0;
          timing=false;
          reader.active=false;
        }
        return;
      }
      if (src!=address && network && now-network<3000) {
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
        address=src;
        reader.address=src;
        pending=true;
      }
      if ((flags&3)!=(p[0]&3)) pending=true;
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
