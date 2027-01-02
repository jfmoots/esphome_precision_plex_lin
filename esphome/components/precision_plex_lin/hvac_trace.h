#pragma once

#include <array>
#include "protocol.h"

namespace precision_plex {

class HvacTrace {
 public:
  void observe(const Frame &frame, uint32_t now) {
    if (frame.len < 5 || frame.len > int(sizeof(frame.bytes))) return;
    size_t slot;
    switch (frame.pid) {
      case 0x76: slot = 0; break;
      case 0x1F: slot = 1; break;
      case 0x37:
        if (frame.bytes[3] != 1 && frame.bytes[3] != 2) return;
        slot = 1 + frame.bytes[3];
        break;
      default: return;
    }
    auto &last = last_[slot];
    last.seen++;
    last.last_seen_ms = now;
    if (last.frame.len == frame.len && std::memcmp(last.frame.bytes, frame.bytes, frame.len) == 0) return;
    last.frame = frame;
    last.uptime_ms = now;
    last.sequence = ++sequence_;
    if (pending_count_ == pending_.size()) {
      dropped_++;
      return;
    }
    pending_[(pending_head_ + pending_count_) % pending_.size()] = last;
    pending_count_++;
  }

  void drain() {
    for (size_t sent = 0; sent < 1 && pending_count_ > 0; sent++) {
      emit_("change", pending_[pending_head_]);
      pending_head_ = (pending_head_ + 1) % pending_.size();
      pending_count_--;
    }
  }

  void report_baseline() const {
    if (pending_count_ != 0) return;
    for (const auto &last : last_) {
      if (last.frame.len != 0) emit_("baseline", last);
    }
  }

  uint32_t dropped() const { return dropped_; }

 private:
  struct Observation {
    Frame frame;
    uint32_t uptime_ms = 0;
    uint32_t sequence = 0;
    uint32_t last_seen_ms = 0;
    uint32_t seen = 0;
  };

  static void emit_(const char *kind, const Observation &observation) {
    static constexpr char digits[] = "0123456789ABCDEF";
    char raw[sizeof(observation.frame.bytes) * 3] = {};
    for (int i = 0; i < observation.frame.len; i++) {
      const uint8_t value = observation.frame.bytes[i];
      raw[i * 3] = digits[value >> 4];
      raw[i * 3 + 1] = digits[value & 0x0F];
      if (i + 1 < observation.frame.len) raw[i * 3 + 2] = ' ';
    }
    ESP_LOGI("LIN_TRACE", "%s seq=%lu uptime_ms=%lu last_seen_ms=%lu seen=%lu pid=%02X raw=%s", kind,
             (unsigned long) observation.sequence, (unsigned long) observation.uptime_ms,
             (unsigned long) observation.last_seen_ms, (unsigned long) observation.seen,
             (unsigned) observation.frame.pid, raw);
  }

  std::array<Observation, 4> last_{};
  std::array<Observation, 16> pending_{};
  size_t pending_head_ = 0;
  size_t pending_count_ = 0;
  uint32_t sequence_ = 0;
  uint32_t dropped_ = 0;
};

}  // namespace precision_plex
