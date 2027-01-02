#pragma once

#include "esphome/components/uart/uart.h"
#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "esphome/core/log.h"

#include "analyzer.h"
#include "version.h"

namespace esphome {
namespace precision_plex_lin {

class PrecisionPlexLinComponent : public Component {
 public:
  static constexpr uint32_t FULL_SNAPSHOT_INTERVAL_MS = 30000;

  void set_uart_parent(uart::UARTComponent *uart_parent) { uart_parent_ = uart_parent; }

  void setup() override {
    ::precision_plex::global_analyzer().release_wireless_tp_mute();
    ESP_LOGI("precision_plex_lin", "Precision Plex LIN %s (Build %s)",
             PRECISION_PLEX_LIN_VERSION, PRECISION_PLEX_LIN_BUILD);
  }

  void loop() override {
    if (uart_parent_ != nullptr) ::precision_plex::global_analyzer().process(uart_parent_);
    const uint32_t now = millis();
#ifdef PLEX_HVAC_TRACE
    auto &trace = ::precision_plex::global_analyzer().hvac_trace();
    trace.drain();
    static uint32_t last_report = 0;
    if (now - last_report >= 30000U) {
      last_report = now;
      ESP_LOGI("LIN_DIAG", "uptime_ms=%lu trace_dropped=%lu",
               (unsigned long)now, (unsigned long)trace.dropped());
      trace.report_baseline();
    }
#endif
    auto &s = ::precision_plex::coach_state();
    const auto &output_result = ::precision_plex::global_analyzer().output_command_result();
    const auto &generator_result = ::precision_plex::global_analyzer().generator_command_result();
    const auto &awning_result = ::precision_plex::global_analyzer().awning_motion_result();
    const auto &bedroom_result = ::precision_plex::global_analyzer().bedroom_motion_result();
    const auto &sofa_result = ::precision_plex::global_analyzer().sofa_motion_result();
    const auto &wardrobe_result = ::precision_plex::global_analyzer().wardrobe_motion_result();
    const bool meaningful_change =
        awning_result.revision != last_awning_motion_revision_ ||
        bedroom_result.revision != last_bedroom_motion_revision_ ||
        sofa_result.revision != last_sofa_motion_revision_ ||
        wardrobe_result.revision != last_wardrobe_motion_revision_ ||
        output_result.revision != last_output_command_revision_ ||
        generator_result.revision != last_generator_command_revision_ ||
        s.outputs.revision != last_outputs_revision_ ||
        s.telemetry.revision != last_telemetry_revision_ ||
        s.power.revision != last_power_revision_ ||
        s.command_intent.revision != last_command_intent_revision_ ||
        s.hvac_zone_1.revision != last_hvac_zone_1_revision_ ||
        s.hvac_zone_2.revision != last_hvac_zone_2_revision_ ||
        s.hvac_aux_revision != last_hvac_aux_revision_;
    const bool heartbeat_due = now - last_snapshot_ms_ >= 2000;
    const bool periodic_full_due =
        last_full_snapshot_ms_ == 0 || now - last_full_snapshot_ms_ >= FULL_SNAPSHOT_INTERVAL_MS;
    if (meaningful_change || heartbeat_due) {
      last_snapshot_ms_ = now;
      const bool full_snapshot = meaningful_change || periodic_full_due;
      if (full_snapshot) last_full_snapshot_ms_ = now;
      s.update_health();
      last_awning_motion_revision_ = awning_result.revision;
      last_bedroom_motion_revision_ = bedroom_result.revision;
      last_sofa_motion_revision_ = sofa_result.revision;
      last_wardrobe_motion_revision_ = wardrobe_result.revision;
      last_output_command_revision_ = output_result.revision;
      last_generator_command_revision_ = generator_result.revision;
      last_outputs_revision_ = s.outputs.revision;
      last_telemetry_revision_ = s.telemetry.revision;
      last_power_revision_ = s.power.revision;
      last_command_intent_revision_ = s.command_intent.revision;
      last_hvac_zone_1_revision_ = s.hvac_zone_1.revision;
      last_hvac_zone_2_revision_ = s.hvac_zone_2.revision;
      last_hvac_aux_revision_ = s.hvac_aux_revision;
      snapshot_sequence_++;
      snapshot_callback_.call(build_snapshot_(full_snapshot, meaningful_change));
    }
  }

  void dump_config() override {
    ESP_LOGCONFIG("precision_plex_lin", "Precision Plex LIN Analyzer:");
    ESP_LOGCONFIG("precision_plex_lin", "  Version: %s", PRECISION_PLEX_LIN_VERSION);
    ESP_LOGCONFIG("precision_plex_lin", "  Legacy build: %s", PRECISION_PLEX_LIN_BUILD);
  }

  float get_setup_priority() const override { return setup_priority::DATA; }

  ::precision_plex::CoachState &state() { return ::precision_plex::coach_state(); }

  const char *firmware_version() const { return PRECISION_PLEX_LIN_FIRMWARE_VERSION; }

  void add_on_snapshot_callback(std::function<void(std::string)> &&callback) {
    snapshot_callback_.add(std::move(callback));
  }

  void release_wireless_tp_mute() {
    ::precision_plex::global_analyzer().release_wireless_tp_mute();
  }

  void queue_pid5e_slot_tx(uint8_t b0, uint8_t b1, const char *label,
                           uint16_t delay_us = 0) {
    ::precision_plex::global_analyzer().queue_pid5e_slot_tx(b0, b1, label, delay_us);
  }

  void set_output(const std::string &key, bool desired, const std::string &request_id) {
    ::precision_plex::global_analyzer().set_output(key, desired, request_id);
  }

  void generator_command(const std::string &key, const std::string &request_id) {
    ::precision_plex::global_analyzer().generator_command(key, request_id);
  }

  bool has_lease_expiry_report() const {
    return ::precision_plex::global_analyzer().has_lease_expiry_report();
  }

  std::string take_lease_expiry_report() {
    return ::precision_plex::global_analyzer().take_lease_expiry_report();
  }

  void awning_motion(const std::string &operation, bool extend, const std::string &request_id, int max_ms) {
    ::precision_plex::global_analyzer().awning_motion(operation, extend, request_id, max_ms);
  }

  void bedroom_slide_motion(const std::string &operation, bool extend,
                            const std::string &request_id, int max_ms) {
    ::precision_plex::global_analyzer().bedroom_slide_motion(operation, extend, request_id, max_ms);
  }

  void sofa_slide_motion(const std::string &operation, bool extend,
                         const std::string &request_id, int max_ms) {
    ::precision_plex::global_analyzer().sofa_slide_motion(operation, extend, request_id, max_ms);
  }

  void wardrobe_slide_motion(const std::string &operation, bool extend,
                             const std::string &request_id, int max_ms) {
    ::precision_plex::global_analyzer().wardrobe_slide_motion(operation, extend, request_id, max_ms);
  }

  void start_awning_jog(bool extend) { ::precision_plex::global_analyzer().start_awning_jog(extend); }
  void stop_awning_jog() { ::precision_plex::global_analyzer().stop_awning_jog(); }

  void trigger_flight_recorder(const char *label, uint32_t duration_ms = 10000) {
    ::precision_plex::global_analyzer().trigger_flight_recorder(label, duration_ms);
  }

 protected:
  static void add_separator_(std::string &out, bool &first) {
    if (!first) out += ',';
    first = false;
  }

  static void add_key_(std::string &out, bool &first, const char *key) {
    add_separator_(out, first);
    out += '"';
    out += key;
    out += "\":";
  }

  static void add_bool_(std::string &out, bool &first, const char *key, bool value) {
    add_key_(out, first, key);
    out += value ? "true" : "false";
  }

  static void add_uint_(std::string &out, bool &first, const char *key, uint32_t value) {
    add_key_(out, first, key);
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%lu", static_cast<unsigned long>(value));
    out += buffer;
  }

  static void add_int_or_null_(std::string &out, bool &first, const char *key, int value) {
    add_key_(out, first, key);
    if (value < 0) {
      out += "null";
      return;
    }
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%d", value);
    out += buffer;
  }

  static void add_float_(std::string &out, bool &first, const char *key, float value) {
    add_key_(out, first, key);
    if (isnan(value)) {
      out += "null";
      return;
    }
    char buffer[24];
    snprintf(buffer, sizeof(buffer), "%.2f", value);
    out += buffer;
  }

  static void add_string_(std::string &out, bool &first, const char *key, const std::string &value) {
    add_key_(out, first, key);
    out += '"';
    for (char ch : value) {
      if (ch == '"' || ch == '\\') out += '\\';
      if (ch == '\n' || ch == '\r' || ch == '\t') {
        out += ' ';
      } else if (static_cast<unsigned char>(ch) >= 0x20) {
        out += ch;
      }
    }
    out += '"';
  }

  std::string build_snapshot_(bool full_snapshot, bool meaningful_change) {
    // Match the Arduino clock used by the LIN frame timestamps.
    const uint32_t now = ::millis();
    auto &s = ::precision_plex::coach_state();
    const bool telemetry_active = s.telemetry.valid && now - s.telemetry.last_seen_ms <= 10000;
    const bool outputs_active = s.outputs.valid && now - s.outputs.last_seen_ms <= 10000;
    const bool power_active = s.power.valid && now - s.power.last_seen_ms <= 10000;
    const bool zone_1_active = s.hvac_zone_1.valid && now - s.hvac_zone_1.last_seen_ms <= 10000;
    const bool zone_2_active = s.hvac_zone_2.valid && now - s.hvac_zone_2.last_seen_ms <= 10000;

    std::string out = "{";
    out.reserve(1800);
    bool first = true;
    add_uint_(out, first, "schema", 1);
    add_string_(out, first, "firmware_version", firmware_version());
    add_uint_(out, first, "snapshot_sequence", snapshot_sequence_);
    add_string_(out, first, "snapshot_reason",
                meaningful_change ? "change" : (full_snapshot ? "periodic_full" : "heartbeat"));
    add_uint_(out, first, "uptime_ms", now);
    add_bool_(out, first, "bus_active", s.lin_bus_active);
    add_bool_(out, first, "telemetry_active", telemetry_active);
    add_bool_(out, first, "outputs_active", outputs_active);
    if (s.outputs.valid) add_uint_(out, first, "outputs_age_ms", now - s.outputs.last_seen_ms);
    add_bool_(out, first, "power_active", power_active);
    add_bool_(out, first, "hvac_zone_1_active", zone_1_active);
    add_bool_(out, first, "hvac_zone_2_active", zone_2_active);
    add_bool_(out, first, "command_intent_capable", true);
#ifndef PRECISION_PLEX_RX_ONLY
    add_bool_(out, first, "output_control_capable", true);
    const auto &output_result = ::precision_plex::global_analyzer().output_command_result();
    const auto &generator_result = ::precision_plex::global_analyzer().generator_command_result();
    add_string_(out, first, "output_request_id", output_result.request_id);
    add_string_(out, first, "output_request_status", output_result.status);
    add_bool_(out, first, "generator_command_capable", true);
    add_string_(out, first, "generator_request_id", generator_result.request_id);
    add_string_(out, first, "generator_request_status", generator_result.status);

    const auto &awning_result = ::precision_plex::global_analyzer().awning_motion_result();
    const auto &bedroom_result = ::precision_plex::global_analyzer().bedroom_motion_result();
    const auto &sofa_result = ::precision_plex::global_analyzer().sofa_motion_result();
    const auto &wardrobe_result = ::precision_plex::global_analyzer().wardrobe_motion_result();
    add_bool_(out, first, "awning_motion_capable", true);
    add_string_(out, first, "awning_motion_request", awning_result.request_id);
    add_string_(out, first, "awning_motion_status", awning_result.status);
    add_bool_(out, first, "bedroom_slide_motion_capable", true);
    add_string_(out, first, "bedroom_slide_motion_request", bedroom_result.request_id);
    add_string_(out, first, "bedroom_slide_motion_status", bedroom_result.status);

    add_bool_(out, first, "sofa_slide_motion_capable", true);
    add_string_(out, first, "sofa_slide_motion_request", sofa_result.request_id);
    add_string_(out, first, "sofa_slide_motion_status", sofa_result.status);

    add_bool_(out, first, "wardrobe_slide_motion_capable", true);
    add_string_(out, first, "wardrobe_slide_motion_request", wardrobe_result.request_id);
    add_string_(out, first, "wardrobe_slide_motion_status", wardrobe_result.status);

#endif
    // An unchanged snapshot is only a liveness signal. Keep its event payload
    // compact; the Home Assistant integration merges these health fields into
    // the most recent change snapshot.
    if (!full_snapshot) {
      out += '}';
      return out;
    }

    add_bool_(out, first, "touchscreen_seen", s.touchscreen_seen);
    add_bool_(out, first, "wireless_tp_seen", s.wireless_tp_seen);
    add_float_(out, first, "packets_per_second", s.packets_per_second);
    add_uint_(out, first, "known_packets", s.known_packets_total);
    add_uint_(out, first, "unknown_packets", s.unknown_packets_total);
    add_uint_(out, first, "crc_errors", s.bad_packets_total);
    add_string_(out, first, "last_pid", s.last_pid_hex);

    add_uint_(out, first, "command_sequence", s.command_intent.sequence);
    add_uint_(out, first, "command_age_ms",
              s.command_intent.sequence == 0 ? 0 : now - s.command_intent.last_seen_ms);
    add_string_(out, first, "command_source", s.command_intent.source);
    add_string_(out, first, "command_key", s.command_intent.key);
    add_string_(out, first, "command_action", s.command_intent.action);
    add_string_(out, first, "command_phase", s.command_intent.phase);
    add_uint_(out, first, "command_opcode", s.command_intent.opcode);
    add_uint_(out, first, "command_argument", s.command_intent.argument);

    add_float_(out, first, "coach_voltage", s.telemetry.house_battery_voltage);
    add_int_or_null_(out, first, "fresh_water_level", s.telemetry.fresh_tank_percent);
    add_int_or_null_(out, first, "grey_water_level", s.telemetry.grey_tank_percent);
    add_int_or_null_(out, first, "black_water_level", s.telemetry.black_tank_percent);
    add_int_or_null_(out, first, "lp_gas_level", s.telemetry.propane_percent);
    add_string_(out, first, "generator_status", s.telemetry.generator_state);
    add_uint_(out, first, "generator_runtime_tenths_digit", s.telemetry.generator_runtime_tenths_digit);
    add_bool_(out, first, "generator_runtime_valid", s.telemetry.generator_runtime_valid);
    if (s.telemetry.generator_runtime_valid) {
      add_uint_(out, first, "generator_runtime_tenths", s.telemetry.generator_runtime_tenths);
      add_float_(out, first, "generator_runtime_hours", s.telemetry.generator_runtime_tenths / 10.0f);
    }

    add_bool_(out, first, "generator_running", s.outputs.generator_running_bit || s.telemetry.generator_state == "running");
    add_bool_(out, first, "awning_light", s.outputs.awning_light);
    add_bool_(out, first, "water_heater", s.outputs.water_heater);
    add_bool_(out, first, "tank_heater", s.outputs.tank_heater);
    add_bool_(out, first, "water_pump", s.outputs.water_pump);
    add_bool_(out, first, "awning_out", s.outputs.awning_extend);
    add_bool_(out, first, "awning_in", s.outputs.awning_retract);
    add_bool_(out, first, "sofa_slide_out", s.outputs.sofa_extend);
    add_bool_(out, first, "sofa_slide_in", s.outputs.sofa_retract);
    add_bool_(out, first, "bed_slide_out", s.outputs.bedroom_slide_extend);
    add_bool_(out, first, "bed_slide_in", s.outputs.bedroom_slide_retract);
    add_bool_(out, first, "wardrobe_slide_out", s.outputs.wardrobe_slide_extend);
    add_bool_(out, first, "wardrobe_slide_in", s.outputs.wardrobe_slide_retract);

    add_bool_(out, first, "ac_converter_present", s.power.ac_converter_present);
    add_bool_(out, first, "ignition_on", s.power.ignition_on);
    add_hvac_zone_(out, first, "hvac_zone_1", s.hvac_zone_1);
    add_hvac_zone_(out, first, "hvac_zone_2", s.hvac_zone_2);
    add_hvac_aux_(out, first, "pid9c", s.hvac_aux_rear);
    add_hvac_aux_(out, first, "piddd", s.hvac_aux_front);
    out += '}';
    return out;
  }

  static void add_hvac_zone_(std::string &out, bool &first, const char *prefix,
                             const ::precision_plex::HVACZoneState &zone) {
    std::string key(prefix);
    add_uint_(out, first, (key + "_room_temp").c_str(), zone.room_temp_f);
    add_uint_(out, first, (key + "_setpoint").c_str(), zone.setpoint_f);
    add_string_(out, first, (key + "_mode").c_str(), zone.mode);
    add_string_(out, first, (key + "_request_phase").c_str(), zone.request_phase);
    add_string_(out, first, (key + "_operating_state").c_str(), zone.operating_state);
    add_string_(out, first, (key + "_fan").c_str(), zone.fan);
    add_bool_(out, first, (key + "_compressor_lockout").c_str(), zone.compressor_lockout);
    add_uint_(out, first, (key + "_lockout_seconds").c_str(), zone.lockout_seconds);
    add_uint_(out, first, (key + "_mode_raw").c_str(), zone.raw_mode);
    add_uint_(out, first, (key + "_status_raw").c_str(), zone.raw_status);
    add_uint_(out, first, (key + "_fan_raw").c_str(), zone.raw_fan);
    if (zone.valid) {
      add_uint_(out, first, (key + "_operating_state_changed_ms").c_str(),
                zone.operating_state_changed_ms);
    }
  }

  static void add_hvac_aux_value_(std::string &out, bool &first, const std::string &key,
                                  const ::precision_plex::HVACAuxValue &position) {
    if (!position.valid) return;
    add_uint_(out, first, key.c_str(), position.value);
    add_uint_(out, first, (key + "_changed_ms").c_str(), position.changed_ms);
  }

  static void add_hvac_aux_(std::string &out, bool &first, const char *prefix,
                            const ::precision_plex::HVACAuxState &zone) {
    const std::string key(prefix);
    add_hvac_aux_value_(out, first, key + "_fan", zone.fan);
    add_hvac_aux_value_(out, first, key + "_context", zone.context);
    add_hvac_aux_value_(out, first, key + "_third", zone.third);
  }

  uart::UARTComponent *uart_parent_{nullptr};
  uint32_t last_snapshot_ms_{0};
  uint32_t last_full_snapshot_ms_{0};
  uint32_t snapshot_sequence_{0};
  uint32_t last_awning_motion_revision_{0};
  uint32_t last_bedroom_motion_revision_{0};
  uint32_t last_sofa_motion_revision_{0};
  uint32_t last_wardrobe_motion_revision_{0};
  uint32_t last_output_command_revision_{0};
  uint32_t last_generator_command_revision_{0};
  uint32_t last_outputs_revision_{0};
  uint32_t last_telemetry_revision_{0};
  uint32_t last_power_revision_{0};
  uint32_t last_command_intent_revision_{0};
  uint32_t last_hvac_zone_1_revision_{0};
  uint32_t last_hvac_zone_2_revision_{0};
  uint32_t last_hvac_aux_revision_{0};
  CallbackManager<void(std::string)> snapshot_callback_;
};

class SnapshotTrigger : public Trigger<std::string> {
 public:
  explicit SnapshotTrigger(PrecisionPlexLinComponent *parent) {
    parent->add_on_snapshot_callback(
        [this](std::string snapshot) { this->trigger(snapshot); });
  }
};

}  // namespace precision_plex_lin
}  // namespace esphome
