#pragma once
#include <cstdint>
#include <cstring>

namespace esphome::lippert_capture {
struct Sample {
  uint32_t id{}, count{}, changes{}, ms{};
  bool extended{}, remote{}, pending{};
  uint8_t dlc{}, bytes[8]{};
};

// Keep one latest payload per ID and frame type. Never allocate per packet.
struct Samples {
  Sample slots[64]{};
  unsigned used{}, cursor{};
  uint32_t total{}, untracked{};
  void add(uint32_t id, bool ext, bool rtr, uint8_t dlc, const uint8_t *data, uint32_t ms) {
    ++total;
    unsigned i = 0;
    while (i < used && (slots[i].id != id || slots[i].extended != ext || slots[i].remote != rtr)) ++i;
    if (i == 64) { ++untracked; return; }
    if (i == used) ++used;
    auto &s = slots[i];
    const unsigned n = rtr ? 0 : (dlc > 8 ? 8 : dlc);
    if (s.count && (s.dlc != dlc || std::memcmp(s.bytes, data, n))) ++s.changes;
    s.id = id;
    s.extended = ext;
    s.remote = rtr;
    s.dlc = dlc;
    std::memcpy(s.bytes, data, n);
    ++s.count;
    s.ms = ms;
    s.pending = true;
  }
  const Sample *next() {
    for (unsigned i = 0; i < used; ++i) {
      auto &s = slots[cursor];
      cursor = (cursor + 1) % used;
      if (s.pending) { s.pending = false; return &s; }
    }
    return nullptr;
  }
};
}
