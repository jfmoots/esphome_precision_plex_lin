#pragma once
#include "samples.h"
#include "checkpoint.h"
#include "esphome/core/preferences.h"
#include "motor_reads.h"
#include "esphome/core/component.h"
namespace esphome::lippert_capture {
class Capture : public Component {
 public:
  void set_acknowledge(bool value) { ack_ = value; }
  Slide sofa{"Sofa",0x2C}, wardrobe{"Wardrobe",0x31}, bedroom{"Bedroom",0xF1};
  void set_sofa_mac(uint64_t mac) { sofa.reader.set_mac(mac); }
  void set_wardrobe_mac(uint64_t mac) { wardrobe.reader.set_mac(mac); }
  void set_bedroom_mac(uint64_t mac) { bedroom.reader.set_mac(mac); }
  void refresh(Slide &slide);
  void read_dtcs(Slide &slide);
  void discover();
  void read_motors();
  void setup() override;
  OtaSnapshot ota{};
  void begin_ota();
  void on_safe_shutdown() override;
  Checkpoint checkpoints[3]{};
  Stationary stationary[3]{};
  ESPPreferenceObject anchors[3]{};
  ESPPreferenceObject flash[3]{};
  Slide *slides[3]{&sofa,&wardrobe,&bedroom};
  void loop() override;
  float get_setup_priority() const override { return setup_priority::LATE; }
 protected:
  bool ack_{false};
  bool busy() const { return sofa.reader.active || wardrobe.reader.active || bedroom.reader.active; }
  void tick_dtcs_(Slide &slide,uint32_t now);
  PidList list_;
  MotorReads reads_;
  void tick_reads_(uint32_t now);
  void tick_list_(uint32_t now);
  Samples samples_;
  uint32_t last_report_{}, last_sample_{}, previous_{};
};
}
