#pragma once
#include "sofa.h"

namespace esphome::lippert_capture {
// Never seed drive, timing or an active command from flash. Only carry the
// sequence forward and publish the old observation on a separate channel.
struct TripRecord {
  uint32_t schema{}, cycle{}, direction{}, began{}, duration{};
  uint64_t shutdown_clock{};
  uint8_t mac[6]{};
  bool matches(const Slide &s) const {
    return schema==0x43504C31 && cycle && cycle<UINT32_MAX &&
      (direction==2 || direction==3) && duration && duration<=90000 &&
      !memcmp(mac,s.reader.mac,6);
  }
};
struct Checkpoint {
  TripRecord saved{};
  bool pending{}, resumed{}, seen_online{};
  uint32_t nonce{}, checked_at{};
  uint64_t last_clock{};
  static bool clear(const Slide &s) {
    return !s.state && !s.observing && !s.message && !(s.flags&1) && !(s.permissions&32);
  }
  void load(Slide &s,TripRecord r,bool clean,uint32_t id) {
    if (!r.matches(s)) return;
    saved=r;
    s.cycle=r.cycle;
    nonce=id;
    pending=clean && r.shutdown_clock && nonce;
  }
  bool observe(const Slide &s,uint32_t now) {
    if (pending || resumed) {
      if (s.status && !clear(s)) pending=resumed=false;
      if (s.ambiguous || s.cycle!=saved.cycle || s.checkpoint_blocked ||
          (seen_online && !s.online(now))) pending=resumed=false;
      if (s.online(now)) seen_online=true;
      if (pending && now>90000) pending=false;
      if ((pending || resumed) && s.online(now) && s.updated[0] &&
          s.updated[0]!=checked_at) {
        const uint32_t interval=s.updated[0]-checked_at;
        checked_at=s.updated[0];
        const auto clock=s.values[0];
        // PID 119 is in ms. Bound the time spent between orderly shutdown
        // and the next boot, allowing small sampling/oscillator error.
        const auto base=last_clock ? last_clock : saved.shutdown_clock;
        const auto tolerance=last_clock ? 500U : 15000U;
        last_clock=clock;
        if (clock<=base || clock+500<base+interval || clock>base+interval+tolerance) pending=resumed=false;
        else if (pending && now>=2500) { pending=false; resumed=true; }
      }
      if (pending && last_clock && now>=2500 && s.fresh(0,now)) {
        pending=false; resumed=true;
      }
      if (resumed && !s.fresh(0,now)) resumed=false;
    }
    if (!s.online(now) || !clear(s) || !s.ended || now-s.ended<2200 ||
        !s.post_seen || s.risks || !s.cycle || s.cycle==saved.cycle) return false;
    TripRecord r{0x43504C31,s.cycle,s.direction,s.began,s.observed_ms,0,{}};
    memcpy(r.mac,s.reader.mac,6);
    if (!r.matches(s)) return false;
    saved=r;
    return true;
  }
  TripRecord shutdown(const Slide &s,uint32_t now) const {
    TripRecord r=saved;
    r.shutdown_clock=0;
    if (s.fresh(0,now) && clear(s) && !s.checkpoint_blocked &&
        s.cycle==r.cycle && r.matches(s) && (resumed ||
        (s.ended && s.post_seen && !s.risks && now-s.ended>=2200)))
      r.shutdown_clock=s.values[0]+uint32_t(now-s.updated[0]);
    return r;
  }
  void describe(const Slide &s,char *out,size_t n) const {
    if (resumed && saved.cycle==s.cycle && clear(s))
      snprintf(out,n,"resume %lu done %lu %lu %lu %lu 0",(unsigned long)nonce,
        (unsigned long)saved.cycle,(unsigned long)saved.direction,
        (unsigned long)saved.began,(unsigned long)saved.duration);
    else snprintf(out,n,"%s",pending?"checking":
        (saved.cycle && saved.cycle==s.cycle && s.ended && !s.risks?"recorded":"none"));
  }
};
}

namespace esphome::lippert_capture {
// A stationary interval has no direction, endpoint or travel duration.
// Only HA knows which endpoint the operator confirmed during this interval.
struct StationaryRecord {
  uint64_t clock{};
  uint32_t epoch{};
  uint8_t mac[6]{};
};
struct Stationary {
  StationaryRecord prior{};
  uint32_t boot{}, epoch{}, checked{}, cycle{}, since{};
  uint64_t clock{};
  void observe(const Slide &s, uint32_t now, uint32_t (*random_id)()) {
    if (!Checkpoint::clear(s) || s.ambiguous || (since && cycle!=s.cycle) ||
        !s.fresh(0,now)) {
      if (since || s.state || s.observing || s.ambiguous || s.checkpoint_blocked)
        prior={};
      epoch=since=checked=0;
      return;
    }
    if (!since) { since=now; cycle=s.cycle; }
    if (checked!=s.updated[0]) {
      auto current=s.values[0];
      auto base=checked ? clock : prior.clock;
      uint64_t expected=base+uint32_t(s.updated[0]-checked);
      if (!current || current<=base || current+500<expected ||
          current>expected+(checked ? 500 : 15000)) {
        epoch=0; prior={}; since=now;
      }
      clock=current;
      checked=s.updated[0];
    }
    if (!epoch && now-since>=2500 && clock) {
      epoch=prior.clock && !memcmp(prior.mac,s.reader.mac,6) ? prior.epoch : random_id();
      prior={};
    }
  }
  StationaryRecord shutdown(const Slide &s,uint32_t now) const {
    StationaryRecord r{};
    if (epoch && cycle==s.cycle && Checkpoint::clear(s) && s.fresh(0,now) &&
        checked==s.updated[0]) {
      r.clock=clock+uint32_t(now-checked);
      r.epoch=epoch;
      memcpy(r.mac,s.reader.mac,6);
    }
    return r;
  }
  void describe(char *out,size_t n) const {
    if (epoch && boot) snprintf(out,n,"%lu %lu",(unsigned long)epoch,(unsigned long)boot);
    else snprintf(out,n,"waiting");
  }
};
}

namespace esphome::lippert_capture {
// ESPHome native OTA blocks CAN dispatch. Capture before the transfer and
// only use this RAM copy during the successful OTA's safe shutdown.
// Keep the original controller timestamps, so transfer time counts toward
// the same 15 second recovery bound as an ordinary software restart.
struct OtaSnapshot {
  uint32_t started{};
  bool active{}, completed{};
  TripRecord trips[3]{};
  StationaryRecord anchors[3]{};
  bool usable(uint32_t now) const {
    return active && completed && now-started < 15000;
  }
};
}
