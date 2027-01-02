#include "lippert_capture.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include <driver/twai.h>
#include <esp_system.h>
#include <esp_random.h>

namespace esphome::lippert_capture {
static constexpr const char *TAG = "lippert_can";

void Capture::begin_ota() {
  ota = {};
  if (!ack_ || is_failed()) return;
  ota.started=millis();
  ota.active=true;
  for (unsigned i=0;i<3;i++) {
    ota.trips[i]=checkpoints[i].shutdown(*slides[i],ota.started);
    ota.anchors[i]=stationary[i].shutdown(*slides[i],ota.started);
  }
}

void Capture::on_safe_shutdown() {
  if (!ack_ || is_failed()) return;
  for (unsigned i=0;i<3;i++) {
    const auto now=millis();
    const bool transfer=ota.usable(now);
    auto r=transfer ? ota.trips[i] : checkpoints[i].shutdown(*slides[i],now);
    if (ota.active && !transfer) r.shutdown_clock=0;
    flash[i].save(&r);
    auto anchor=transfer ? ota.anchors[i] : stationary[i].shutdown(*slides[i],now);
    if (ota.active && !transfer) anchor={};
    anchors[i].save(&anchor);
  }
  global_preferences->sync();
}

void Capture::setup() {
  if (ack_) for (unsigned i=0;i<3;i++) {
    stationary[i].boot=esp_random();
    anchors[i]=global_preferences->make_preference<StationaryRecord>(0x50505850u+i,true);
    StationaryRecord old{}, empty{};
    if (anchors[i].load(&old) && old.clock && anchors[i].save(&empty) &&
        global_preferences->sync() && esp_reset_reason()==ESP_RST_SW)
      stationary[i].prior=old;
    flash[i]=global_preferences->make_preference<TripRecord>(0x50505840u+i,true);
    TripRecord r{};
    if (!flash[i].load(&r) || !r.matches(*slides[i])) continue;
    auto consumed=r;
    consumed.shutdown_clock=0;
    const bool clean=r.shutdown_clock && flash[i].save(&consumed) &&
                     global_preferences->sync() && esp_reset_reason()==ESP_RST_SW;
    checkpoints[i].load(*slides[i],r,clean,esp_random());
  }
  auto mode = ack_ ? TWAI_MODE_NORMAL : TWAI_MODE_LISTEN_ONLY;
  twai_general_config_t cfg = TWAI_GENERAL_CONFIG_DEFAULT(GPIO_NUM_11, GPIO_NUM_12, mode);
  cfg.tx_queue_len = 0;
  cfg.rx_queue_len = 128;
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_250KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  auto err = twai_driver_install(&cfg, &timing, &filter);
  if (err == ESP_OK) {
    err = twai_start();
    if (err != ESP_OK) twai_driver_uninstall();
  }
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "CAN disabled: %s", esp_err_to_name(err));
    mark_failed();
    return;
  }
  ESP_LOGI(TAG, "250 kbps %s, TX=11 RX=12", ack_ ? "normal ACK" : "listen-only");
}

void Capture::discover() {
  if (sofa.address!=0x27 || !sofa.online(millis()) || busy() || !ack_ || is_failed() || reads_.active() || !list_.start(millis())) {
    ESP_LOGW(TAG, "Inventory refused: check ACK, idle sofa identity, A0 conflict or cooldown");
    return;
  }
  ESP_LOGI(TAG, "PID list started");
}

void Capture::tick_list_(uint32_t now) {
  if (!list_.active) return;
  if (!list_.ready(now) || now-list_.last_run > 90000) {
    list_.active = false;
    ESP_LOGW(TAG, "Inventory stopped (guard)");
    return;
  }
  if (now-list_.sent < (list_.waiting ? 1200u : 250u)) return;
  if (list_.attempts >= 3) {
    ESP_LOGW(TAG, "PID page %u timed out", list_.page);
    list_.active = false;
    return;
  }
  twai_message_t q{};
  q.identifier = PidList::REQUEST;
  q.extd = 1;
  q.ss = 1;  // single shot, no automatic retransmissions
  q.data_length_code = 2;
  q.data[0] = uint8_t(list_.page >> 8);
  q.data[1] = uint8_t(list_.page);
  if (twai_transmit(&q, 0) != ESP_OK) {
    list_.active = false;
    ESP_LOGW(TAG, "PID list TX unavailable");
    return;
  }
  list_.waiting = true;
  list_.sent = now;
  ++list_.attempts;
}

void Capture::read_motors() {
  if (sofa.address!=0x27 || !sofa.online(millis()) || busy() || !ack_ || is_failed() || !reads_.start(millis(), list_)) {
    ESP_LOGW(TAG, "Motor reads refused by idle, address or cooldown guard");
    return;
  }
  ESP_LOGI(TAG, "Motor reads started");
}

void Capture::tick_reads_(uint32_t now) {
  if (!reads_.active()) return;
  if (!list_.ready(now) || now-reads_.started > 25000) {
    reads_.stop();
    ESP_LOGW(TAG, "Motor reads stopped by guard");
    return;
  }
  const unsigned pid = MotorReads::ids[reads_.index];
  if (reads_.waiting) {
    if (now-reads_.last < 1500) return;
    ESP_LOGW(TAG, "Read PID=%u timeout", pid);
    if (!reads_.index) reads_.stop();
    else reads_.advance(now);
    return;
  }
  if (now-reads_.last < 500) return;
  twai_message_t q{};
  q.identifier = MotorReads::request;
  q.extd = 1;
  q.ss = 1;
  q.data_length_code = 2;  // PID alone is a read. Never append a value.
  q.data[0] = uint8_t(pid >> 8);
  q.data[1] = uint8_t(pid);
  if (twai_transmit(&q, 0) != ESP_OK) {
    reads_.stop();
    ESP_LOGW(TAG, "Motor read TX unavailable");
    return;
  }
  reads_.last=now;
  reads_.waiting=true;
  ESP_LOGI(TAG, "Read PID=%u requested", pid);
}

void Capture::refresh(Slide &slide) {
  const auto now=millis();
  if (!ack_ || is_failed() || list_.active || reads_.active() || busy() ||
      !slide.online(now) || !slide.reader.ready(now,slide.target) || list_.conflict) return;
  if ((slide.pending || !slide.completed || now-slide.completed>=120000) &&
      (!slide.reader.started || now-slide.reader.started>=30000)) {
    read_dtcs(slide);
    return;
  }
  if (slide.sent && now-slide.sent<4000) return;
  const unsigned pid=slide.next_pid(now);
  twai_message_t q{};
  q.identifier=0x02800011u | (slide.address<<8);
  q.extd=1;
  q.ss=1;
  q.data_length_code=2;
  // PID read: exactly two ID bytes. Never append a value.
  q.data[0]=uint8_t(pid>>8);
  q.data[1]=uint8_t(pid);
  if (twai_transmit(&q,0)==ESP_OK) slide.requested(pid,now);
}

void Capture::read_dtcs(Slide &slide) {
  if (busy() || !ack_ || is_failed() || reads_.active() || list_.active || list_.conflict || !slide.online(millis()) || !slide.reader.start(millis(),slide.target)) {
    ESP_LOGW(TAG, "DTC read refused by identity, idle or cooldown guard");
    return;
  }
  ESP_LOGI(TAG, "%s DTC read started",slide.name);
}

void Capture::tick_dtcs_(Slide &slide,uint32_t now) {
  if (!slide.reader.active) return;
  if (list_.conflict || !slide.online(now) || !slide.reader.ready(now,slide.target) || now-slide.reader.started>90000 || (slide.reader.waiting && now-slide.reader.last>2000)) {
    slide.reader.active=false;
    ESP_LOGW(TAG, "DTC read stopped by guard or timeout");
    return;
  }
  if (slide.reader.waiting || now-slide.reader.last<300) return;
  const auto query=slide.reader.query();
  twai_message_t q{};
  q.identifier=query.id;
  q.extd=1;
  q.ss=1;
  q.data_length_code=query.len;
  q.data[0]=query.first;
  q.data[1]=query.second;
  if (twai_transmit(&q,0)!=ESP_OK) {
    slide.reader.active=false;
    ESP_LOGW(TAG, "DTC read TX unavailable");
    return;
  }
  slide.reader.last=now;
  slide.reader.waiting=true;
}

void Capture::loop() {
  const uint32_t now = millis();
  const uint32_t start = micros();
  twai_message_t f{};
  // Late setup puts this after the LIN component. Never wait for CAN.
  for (unsigned i = 0; i < 16 && micros() - start < 250; ++i) {
    if (twai_receive(&f, 0) != ESP_OK) break;
    if (!f.rtr && !f.extd) list_.observe(f.identifier, f.data, f.data_length_code, now);
    if (f.extd && !f.rtr && (f.identifier >> 18 & 255) == 0xA0) list_.conflict = true;
    if (f.extd && !f.rtr && f.identifier == PidList::RESPONSE) {
      const auto result = list_.accept(f.data, f.data_length_code, now);
      if (result == PidList::REJECT) ESP_LOGW(TAG, "PID list rejected, DLC=%u", unsigned(f.data_length_code));
      if (result == PidList::MORE || result == PidList::DONE) {
        ESP_LOGI(TAG, "PID page=%u count=%u entries=%u:%02X,%u:%02X", list_.page-1, list_.count,
                 PidList::word(f.data+2), unsigned(f.data[4]), PidList::word(f.data+5), unsigned(f.data[7]));
        if (result == PidList::DONE) ESP_LOGI(TAG, "PID list complete");
      }
    }
    if (f.extd && !f.rtr && f.identifier == MotorReads::response &&
        reads_.matches(f.data, f.data_length_code)) {
      const unsigned len=f.data_length_code;
      const unsigned pid=MotorReads::ids[reads_.index];
      const bool rejected=PidList::word(f.data)==0;
      if (rejected) {
        ESP_LOGI(TAG, "Read PID=%u rejected code=%02X %s", pid, unsigned(f.data[4]),
                 f.data[4]==4 ? "UNKNOWN_ID" : "see IDS response table");
      } else {
        ESP_LOGI(TAG, "Read PID=%u value bytes=%u", pid, len-2);
      }
      if (!reads_.index && rejected) reads_.stop();
      else reads_.advance(now);
      if (!reads_.active()) ESP_LOGI(TAG, "Motor reads ended");
    }
    for (auto *item : {&sofa, &wardrobe, &bedroom}) {
      auto &slide=*item;
      if (!f.extd && !f.rtr) slide.monitor(f.identifier,f.data,f.data_length_code,now);
      if (f.extd && !f.rtr && f.identifier==((slide.address<<18)|0x1A011u) &&
          f.data_length_code>=3 && f.data_length_code<=6 && PidList::word(f.data)==43 && slide.online(now)) {
        uint32_t raw=0;
        for (unsigned i=2;i<f.data_length_code;++i) raw=(raw<<8)|f.data[i];
        slide.voltage_raw=raw;
        slide.voltage_at=now;
      }
      if (f.extd && !f.rtr && f.identifier==((slide.address<<18)|0x1A011u)) {
        const auto pid=slide.expected;
        if (slide.accept_extra(f.data,f.data_length_code,now))
          ESP_LOGI(TAG,"%s diagnostic PID=%u received",slide.name,pid);
        else if (pid && now-slide.sent<2000 && f.data_length_code==5 &&
                 PidList::word(f.data)==0 && PidList::word(f.data+2)==pid) {
          ESP_LOGW(TAG,"%s PID=%u rejected code=%02X",slide.name,pid,unsigned(f.data[4]));
          slide.expected=0;
        }
      }
      if (f.extd && !f.rtr && slide.reader.active && (f.identifier>>18)==slide.address) {
        const auto r=slide.reader.accept(f.identifier,f.data,f.data_length_code,now);
        slide.record(r,slide.reader,f.data,now);
        if (r==DtcReader::ERROR_REPLY) ESP_LOGW(TAG, "DTC read error DLC=%u",unsigned(f.data_length_code));
        if (r==DtcReader::COUNT) ESP_LOGI(TAG,"%s DTC count=%u",slide.name,slide.reader.count);
        if (r==DtcReader::PAGE) {
          ESP_LOGI(TAG,"%s DTC page=%u entries=%u:%02X,%u:%02X",slide.name,slide.reader.page-1,
                   PidList::word(f.data+2),unsigned(f.data[4]),PidList::word(f.data+5),unsigned(f.data[7]));
        }
        if ((r==DtcReader::COUNT || r==DtcReader::PAGE) && !slide.reader.active) ESP_LOGI(TAG,"%s DTC read complete",slide.name);
      }
    }
    samples_.add(f.identifier, f.extd, f.rtr, f.data_length_code, f.data, now);
  }
  if (ack_) for (unsigned i=0;i<3;i++) {
    stationary[i].observe(*slides[i],now,esp_random);
    if (checkpoints[i].observe(*slides[i],now))
      flash[i].save(&checkpoints[i].saved);
  }
  tick_dtcs_(sofa,now);
  tick_dtcs_(wardrobe,now);
  tick_dtcs_(bedroom,now);
  tick_list_(now);
  tick_reads_(now);
  if (now - last_report_ >= 5000) {
    twai_status_info_t st{};
    if (twai_get_status_info(&st) == ESP_OK) {
      ESP_LOGI(TAG, "%s dt=%ums frames=%u total=%u ids=%u queued=%u missed=%u overrun=%u errors=%u untracked=%u",
               ack_ ? "ACK" : "silent", unsigned(now-last_report_), unsigned(samples_.total-previous_),
               unsigned(samples_.total), samples_.used, unsigned(st.msgs_to_rx), unsigned(st.rx_missed_count),
               unsigned(st.rx_overrun_count), unsigned(st.bus_error_count), unsigned(samples_.untracked));
    } else {
      ESP_LOGW(TAG, "CAN status unavailable");
    }
    previous_ = samples_.total;
    last_report_ = now;
    return;
  }
  if (now - last_sample_ < 100) return;
  last_sample_ = now;
  const auto *s = samples_.next();
  if (!s) return;
  char hex[17]{};
  constexpr char digits[] = "0123456789ABCDEF";
  for (unsigned i = 0; !s->remote && i < s->dlc && i < 8; ++i) {
    hex[2*i] = digits[s->bytes[i] >> 4];
    hex[2*i+1] = digits[s->bytes[i] & 15];
  }
  ESP_LOGI(TAG, "ms=%u %s id=0x%03X dlc=%u data=%s count=%u changes=%u", unsigned(s->ms),
           s->extended ? "EXT" : "STD", unsigned(s->id), unsigned(s->dlc), s->remote ? "RTR" : hex,
           unsigned(s->count), unsigned(s->changes));
}
}
