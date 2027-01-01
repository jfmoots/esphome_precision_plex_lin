#pragma once
#include <cstdint>
namespace esphome::lippert_capture {
// Only the IDS-CAN PID_READ_LIST message. Fixed source A0 and sofa address 27.
struct PidList {
  static constexpr uint32_t REQUEST = (0xA0u << 18) | (0x27u << 8) | 0x10u;
  static constexpr uint32_t RESPONSE = (0x27u << 18) | (1u << 16) | (0xA0u << 8) | 0x10u;
  uint32_t identity{}, idle{}, sent{}, last_run{};
  bool conflict{}, active{}, waiting{};
  unsigned page{}, attempts{}, count{}, received{};
  static unsigned word(const uint8_t *p) { return (unsigned(p[0]) << 8) | p[1]; }
  void observe(uint32_t id, const uint8_t *p, unsigned len, uint32_t now) {
    if ((id & 255) == 0xA0) conflict = true;
    if (id == 0x227) identity = len == 8 && word(p) == 80 && p[3] == 33 ? now : 0;
    if (id == 0x327) idle = len == 6 && p[0] == 0xC0 ? now : 0;
  }
  bool ready(uint32_t now) const {
    return !conflict && identity && idle && now-identity < 2500 && now-idle < 2500;
  }
  bool start(uint32_t now) {
    if (active || !ready(now) || (last_run && now-last_run < 30000)) return false;
    active = true;
    waiting = false;
    page = attempts = count = received = 0;
    sent = last_run = now;
    return true;
  }
  enum Result { IGNORE, REJECT, MORE, DONE };
  Result accept(const uint8_t *p, unsigned len, uint32_t now) {
    if (!active || !waiting) return IGNORE;
    if (len == 8 && word(p) != page) return IGNORE;
    if (len != 8 || (!page && word(p+2) > 512)) {
      active = false;
      return REJECT;
    }
    if (!page) count = word(p+2);
    received += page ? 2 : 1;
    ++page;
    attempts = 0;
    waiting = false;
    sent = now;
    active = received < count;
    return active ? MORE : DONE;
  }
};
}
