#pragma once
#include "pid_list.h"
#include <cstring>
namespace esphome::lippert_capture {
struct DtcReader {
  explicit DtcReader(uint8_t suffix=0x2C) : mac{0,0,0,17,17,suffix} {}
  uint8_t mac[6];
  void set_mac(uint64_t value) {
    for (unsigned i=0; i<6; ++i) mac[i]=uint8_t(value >> (8*(5-i)));
  }
  unsigned address{0x27};
  uint32_t mac_seen{}, last{}, started{};
  unsigned count{}, page{};
  bool active{}, waiting{};
  void observe(const uint8_t *p, unsigned len, uint32_t now) {
    mac_seen = len==8 && !std::memcmp(p+2, mac, 6) ? now : 0;
  }
  bool ready(uint32_t now, const PidList &l) const {
    return mac_seen && now-mac_seen<2500 && l.ready(now) && !l.active;
  }
  bool start(uint32_t now, const PidList &l) {
    if (active || !ready(now,l) || (started && now-started<30000)) return false;
    active=true;
    waiting=false;
    page=count=0;
    last=started=now;
    return true;
  }
  // Only the fixed count query and indexed reads. No user payload or clear operation.
  struct Query { uint32_t id; uint8_t len, first, second; };
  Query query() const {
    if (!count) return {0x02800031u | (address<<8),1,0,0};
    return {0x02800030u | (address<<8),2,uint8_t(page>>8),uint8_t(page)};
  }
  enum Result { IGNORE, ERROR_REPLY, COUNT, PAGE };
  Result accept(uint32_t id, const uint8_t *p, unsigned len, uint32_t now) {
    if (!active || !waiting || id!=((address<<18) | (count ? 0x1A030u : 0x1A031u))) return IGNORE;
    if (len==8 && count && PidList::word(p)!=page) return IGNORE;
    waiting=false;
    last=now;
    if (len!=8 || (!count && PidList::word(p+2)>512)) {
      active=false;
      return ERROR_REPLY;
    }
    if (!count) {
      count=PidList::word(p+2);
      active=count!=0;
      return COUNT;
    }
    ++page;
    active=page*2<count;
    return PAGE;
  }
};
}
