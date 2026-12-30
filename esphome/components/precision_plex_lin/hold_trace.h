#pragma once
#include <cstdint>
#include <cstdio>
#include "esphome/core/log.h"

namespace precision_plex {
// All timestamps are local processing times. A write is not proof of reception.
struct HoldTrace {
  uint32_t start=0, last_tx=0, last_pid=0, max_tx=0, max_pid=0, first_skip=0;
  uint32_t writes=0, skipped=0, bad=0, long_tx=0, pid_count=0, off_at=0;
  uint32_t peak_queue=0, queue_at=0, end_gap=0, first_long=0;
  uint32_t starts=0,first_start=0,first_hold_delay=0;
  bool started=false;
  // Unsigned subtraction tolerates micros() wrap. These are firmware events,
  // not electrical measurements of the TP pad or the LIN bus.
  uint32_t mute_us=0, first_header_us=0, tx_us=0, tx_done_us=0;
  uint32_t hold_us=0, active_us=0, unmute_us=0;
  unsigned headers=0, busy=0, pre_tx_frames=0;
  bool active_seen=false;
  void start_header(uint32_t now,bool queued) {
    if (++headers==1) first_header_us=now-mute_us;
    if (queued) ++busy;
  }
  // Keep a rolling tail even if a long command fills the buffer.
  struct Event { uint32_t at; char kind; };
  Event tail[16]{};
  uint32_t count=0;
  void mark(uint32_t now,char kind) { tail[count++%16]={now-start,kind}; }
  void begin(uint32_t now) { *this=HoldTrace{}; start=now; }
  void sent(uint32_t now,bool hold) {
    if (hold) {
      if (++writes==1) first_hold_delay=now-first_start;
    } else if (++starts==1) {
      first_start=now;
    }
    if (started) {
      const uint32_t gap=now-last_tx;
      if (gap>max_tx) max_tx=gap;
      if (gap>135 && ++long_tx==1) first_long=now-start;
    }
    started=true;
    last_tx=now; mark(now,hold?'H':'S');
  }
  void skip(uint32_t now,uint32_t queued) {
    if (++skipped==1) first_skip=now-start;
    if (queued>peak_queue) { peak_queue=queued; queue_at=now-start; }
    mark(now,'Q');
  }
  void feedback(uint32_t now,bool moving,bool observed) {
    if (pid_count++ && now-last_pid>max_pid) max_pid=now-last_pid;
    last_pid=now;
    if (observed && !moving && !off_at) off_at=now-start;
    mark(now,moving?'1':'0');
  }
  void release(uint32_t now) {
    if (started) end_gap=now-last_tx;
    mark(now,'R');
  }
  void report(const char *tag,bool extend,const char *status,const char *request,
              uint32_t loop_gap,uint32_t renew_gap,uint32_t renewals) const {
    ESP_LOGI("LIN_HOLD","target=%s dir=%s status=%s request=%.40s holds=%u skipped_busy=%u first_skip_ms=%u max_queue=%u queue_at_ms=%u max_tx_gap_ms=%u gaps_gt135=%u first_long_ms=%u release_gap_ms=%u max_loop_ms=%u renewals=%u max_renew_ms=%u pid32=%u max_pid32_gap_ms=%u off_ms=%u bad_frames=%u",
      tag,extend?"out":"in",status,request,(unsigned)writes,(unsigned)skipped,(unsigned)first_skip,
      (unsigned)peak_queue,(unsigned)queue_at,(unsigned)max_tx,(unsigned)long_tx,(unsigned)first_long,
      (unsigned)end_gap,(unsigned)loop_gap,(unsigned)renewals,(unsigned)renew_gap,(unsigned)pid_count,
      (unsigned)max_pid,(unsigned)off_at,(unsigned)bad);
    ESP_LOGI("LIN_SETTLE","target=%s request=%.40s mute_us=%u headers=%u first_header_after_mute_us=%u queued=%u pre_tx_pid5e=%u tx_started=%u mute_to_tx_us=%u tx_flush_us=%u tx_to_hold_us=%u tx_to_active_us=%u mute_length_us=%u",
      tag,request,(unsigned)mute_us,headers,(unsigned)first_header_us,
      busy,pre_tx_frames,(unsigned)started,(unsigned)(started?tx_us-mute_us:0),
      (unsigned)(started?tx_done_us-tx_us:0),(unsigned)(writes?hold_us-tx_us:0),
      (unsigned)(active_seen?active_us-tx_us:0),(unsigned)(unmute_us-mute_us));
    char line[192]={};
    size_t pos=0;
    for (uint32_t n=count>16?count-16:0;n<count;n++) {
      const Event &e=tail[n%16];
      if (pos+13>=sizeof(line)) break;
      pos+=snprintf(line+pos,sizeof(line)-pos,"%u%c ",(unsigned)e.at,e.kind);
    }
    ESP_LOGI("LIN_HOLD","armed_ms=%u starts=%u first_hold_delay_ms=%u tail_ms=%s",(unsigned)start,(unsigned)starts,(unsigned)first_hold_delay,line);
  }
};
}
