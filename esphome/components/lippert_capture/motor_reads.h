#pragma once
#include "pid_list.h"
namespace esphome::lippert_capture {
// A fixed diagnostic sequence. No user-supplied PID, address or value.
struct MotorReads {
  static constexpr uint16_t ids[] = {43,167,168,412,413,414,415,416,43};
  static constexpr unsigned size = sizeof(ids)/sizeof(ids[0]);
  static constexpr uint32_t request = PidList::REQUEST + 1;
  static constexpr uint32_t response = PidList::RESPONSE + 1;
  unsigned index{size};
  uint32_t last{}, started{};
  bool waiting{};
  bool active() const { return index < size; }
  bool start(uint32_t now, const PidList &l) {
    if (active() || l.active || !l.ready(now) || (started && now-started<30000)) return false;
    index=0;
    waiting=false;
    last=started=now;
    return true;
  }
  void stop() { index=size; waiting=false; }
  bool matches(const uint8_t *p, unsigned len) const {
    if (!active() || !waiting || len<3 || len>8) return false;
    const unsigned prefix=PidList::word(p);
    return prefix==ids[index] ||
           (!prefix && (len==5 || len==7) && PidList::word(p+2)==ids[index]);
  }
  void advance(uint32_t now) { ++index; waiting=false; last=now; }
};
}
