#pragma once

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/ble_client/ble_client.h"
#include "esphome/components/precision_plex_lin/precision_plex_lin.h"
#include "esphome/components/wireless_tp_advertisement/wireless_tp_advertisement.h"
#include "esphome/core/log.h"
#include <esp_heap_caps.h>

#include <algorithm>
#include <array>
#include <vector>

namespace bridge_ble_test {

class AwningTest : public esphome::ble_client::BLEClientNode {
 public:
  void setup(esphome::ble_client::BLEClient &client,
             esphome::wireless_tp_advertisement::Watcher &advertisements,
             esphome::binary_sensor::BinarySensor *connection) {
    connection_ = connection;
    connection_->publish_state(false);
    advertisements_ = &advertisements;
    client.register_ble_node(this);
    client.set_enabled(false);
  }

  void set_passive_scan(bool enabled) {
    if (phase_ != Phase::Idle || link_open_ || await_lin_) {
      ESP_LOGW(TAG, "Wait for the current command before changing the scan mode");
      return;
    }
    using esphome::esp32_ble_tracker::ScannerState;
    auto *tracker = esphome::esp32_ble_tracker::global_esp32_ble_tracker;
    tracker->set_scan_continuous(enabled);
    if (enabled && tracker->get_scanner_state() == ScannerState::IDLE) tracker->start_scan();
    if (!enabled && tracker->get_scanner_state() == ScannerState::RUNNING) tracker->stop_scan();
    ESP_LOGI(TAG, "Passive scan between commands: %s", enabled ? "on" : "off");
  }

  void set_recent_advertisement(bool enabled) {
    if (phase_ != Phase::Idle || link_open_ || await_lin_) {
      ESP_LOGW(TAG, "Wait for the current command before changing advertisement reuse");
      return;
    }
    reuse_advertisement_ = enabled;
    ESP_LOGI(TAG, "Recent advertisement reuse: %s", enabled ? "on" : "off");
  }

  std::string pairing_status() {
    if (connection_ == nullptr) return "Starting";
    if (pairing_ && phase_ != Phase::Idle) return "Pairing";
    return bond_saved_() ? "Paired" : "Unpaired";
  }

  bool can_start_pilot() {
    return pilot_ == Pilot::Inactive && phase_ == Phase::Idle && !link_open_ && !await_lin_ &&
           parent()->state() == esphome::esp32_ble_tracker::ClientState::IDLE;
  }

  bool restore_pilot() {
    if (!can_start_pilot() || !esphome::esp32_ble::global_ble->is_active()) return false;
    set_passive_scan(true);
    set_recent_advertisement(true);
    return true;
  }

  void start_pilot(bool desired, const std::string &test_mode) {
    desired_ = desired;
    if (test_mode == "decline") {
      // Return the same explicit pre-write refusal as a rejected BLE session.
      pilot_ = Pilot::NotSent;
    } else if (test_mode != "normal") {
      // Diagnostic for the HA path where delivery could not be established.
      pilot_ = Pilot::Unknown;
    } else if (!fresh_outputs_(millis())) {
      pilot_ = Pilot::NotSent;
    } else if (precision_plex::coach_state().outputs.awning_light == desired_) {
      pilot_ = Pilot::Already;
    } else {
      pilot_ = Pilot::Pending;
      pilot_already_ = false;
      toggle_queued_ = false;
      lin_confirmed_ = false;
      idle_acknowledged_ = false;
      start(false);
    }
  }

  bool pilot_done() const { return pilot_ != Pilot::Pending; }

  const char *finish_pilot() {
    const char *status = "unknown";
    switch (pilot_) {
      case Pilot::Confirmed: status = "confirmed"; break;
      case Pilot::Already: status = "already"; break;
      case Pilot::NotSent: status = "not_sent"; break;
      default: break;
    }
    ESP_LOGI(TAG, "Awning BLE pilot result: %s", status);
    pilot_ = Pilot::Inactive;
    return status;
  }

  void start(bool pairing) {
    using esphome::esp32_ble_tracker::ClientState;
    if (phase_ != Phase::Idle || await_lin_ || link_open_ || parent()->state() != ClientState::IDLE) {
      ESP_LOGW(TAG, "A BLE test is already active or the client is not ready");
      return;
    }
    if (!pairing && (!bond_saved_() || !fresh_outputs_(millis()))) {
      ESP_LOGW(TAG, "Toggle requires a saved Wireless TP bond and fresh LIN PID32");
      return;
    }
    pairing_ = pairing;
    command_started_ = millis();
    phase_ = Phase::Connecting;
    logged_connect_start_ = false;
    recent_attempt_ = false;
    mark_lin_counters_();
    parent()->set_enabled(true);
    sample_("start", command_started_);
    auto *tracker = esphome::esp32_ble_tracker::global_esp32_ble_tracker;
    if (!pairing && reuse_advertisement_ && advertisements_->recent(command_started_)) {
      ESP_LOGI(TAG, "Using recent advertisement, age=%lu ms, RSSI=%d dBm",
               static_cast<unsigned long>(advertisements_->age(command_started_)), advertisements_->rssi());
      parent()->set_remote_addr_type(advertisements_->address_type());
      parent()->set_state(ClientState::DISCOVERED);
      recent_attempt_ = true;
      return;
    }
    ESP_LOGI(TAG, "Waiting for a new advertisement");
    if (tracker->get_scanner_state() == esphome::esp32_ble_tracker::ScannerState::IDLE) tracker->start_scan();
  }

  void gattc_event_handler(esp_gattc_cb_event_t event, esp_gatt_if_t,
                           esp_ble_gattc_cb_param_t *param) override {
    switch (event) {
      case ESP_GATTC_CONNECT_EVT:
        if (phase_ != Phase::Idle) {
          link_open_ = true;
          connection_->publish_state(true);
          sample_("connected", millis());
        }
        break;
      case ESP_GATTC_DISCONNECT_EVT:
        if (link_open_) {
          link_open_ = false;
          connection_->publish_state(false);
          sample_("radio disconnected", millis());
        }
        break;
      case ESP_GATTC_SEARCH_CMPL_EVT:
        if (phase_ == Phase::Connecting) {
          services_ready_(param->search_cmpl.status, param->search_cmpl.searched_service_source);
        }
        break;
      case ESP_GATTC_WRITE_CHAR_EVT:
        if (param->write.handle == control_handle_) write_completed_(param->write.status);
        break;
      case ESP_GATTC_CLOSE_EVT:
        if (phase_ != Phase::Idle) {
          sample_("GATT closed", millis());
          if (phase_ != Phase::Closing) ESP_LOGW(TAG, "Wireless TP closed before the sequence completed");
          reset_();
        }
        break;
      default:
        break;
    }
  }

  void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param) override {
    if (event == ESP_GAP_BLE_PASSKEY_REQ_EVT &&
        parent()->check_addr(param->ble_security.ble_req.bd_addr)) {
      esp_ble_passkey_reply(param->ble_security.ble_req.bd_addr,
                            pairing_ && phase_ == Phase::Authenticating, 0);
    } else if (event == ESP_GAP_BLE_NC_REQ_EVT &&
               parent()->check_addr(param->ble_security.key_notif.bd_addr)) {
      esp_ble_confirm_reply(param->ble_security.key_notif.bd_addr,
                            pairing_ && phase_ == Phase::Authenticating);
    }
    if (phase_ != Phase::Authenticating) return;
    if (event == ESP_GAP_BLE_AUTH_CMPL_EVT &&
        parent()->check_addr(param->ble_security.auth_cmpl.bd_addr)) {
      if (!param->ble_security.auth_cmpl.success) {
        ESP_LOGW(TAG, "BLE authentication failed, reason 0x%02X",
                 param->ble_security.auth_cmpl.fail_reason);
        close_();
        return;
      }
      authenticated_();
    }
  }

  void tick() {
    const uint32_t now = millis();
    if (pilot_ == Pilot::Pending && phase_ == Phase::Idle && !link_open_ && !await_lin_ &&
        parent()->state() == esphome::esp32_ble_tracker::ClientState::IDLE) {
      if (pilot_already_) {
        pilot_ = Pilot::Already;
      } else if (!toggle_queued_) {
        pilot_ = Pilot::NotSent;
      } else {
        pilot_ = lin_confirmed_ && idle_acknowledged_ ? Pilot::Confirmed : Pilot::Unknown;
      }
    }
    if (await_lin_) {
      const auto &outputs = precision_plex::coach_state().outputs;
      if (fresh_outputs_(now) && outputs.revision != starting_revision_ &&
          outputs.awning_light != starting_light_) {
        ESP_LOGI(TAG, "PID32 confirmed %s at +%lu ms",
                 outputs.awning_light ? "On" : "Off",
                 static_cast<unsigned long>(outputs.last_seen_ms - command_started_));
        sample_("LIN confirmed", now);
        lin_confirmed_ = true;
        await_lin_ = false;
      } else if (now - command_sent_ >= 4000) {
        ESP_LOGW(TAG, "LIN did not confirm a light change within 4 seconds");
        await_lin_ = false;
      }
    }

    if (phase_ == Phase::Idle) return;
    if (phase_ == Phase::Connecting && recent_attempt_ && !link_open_ &&
        parent()->state() == esphome::esp32_ble_tracker::ClientState::IDLE) {
      ESP_LOGW(TAG, "Cached-address connection ended before connecting; waiting for a fresh advertisement");
      recent_attempt_ = false;
      logged_connect_start_ = false;
      auto *tracker = esphome::esp32_ble_tracker::global_esp32_ble_tracker;
      if (tracker->get_scanner_state() == esphome::esp32_ble_tracker::ScannerState::IDLE) tracker->start_scan();
    }
    if (phase_ == Phase::Connecting && !logged_connect_start_) {
      using esphome::esp32_ble_tracker::ClientState;
      const auto state = parent()->state();
      if (state == ClientState::DISCOVERED || state == ClientState::CONNECTING) {
        logged_connect_start_ = true;
        sample_("advertisement handed to connector", now);
      }
    }
    if (phase_ == Phase::Closing) {
      if (parent()->state() == esphome::esp32_ble_tracker::ClientState::IDLE) reset_();
      return;
    }
    if (phase_ == Phase::Hold && now - hold_started_ >= 250) {
      phase_ = Phase::IdleWrite;
      write_(IDLE_FRAME);
    } else if (now - command_started_ >= 12000) {
      ESP_LOGW(TAG, "BLE test timed out");
      esphome::esp32_ble_tracker::global_esp32_ble_tracker->stop_scan();
      close_();
    }
  }

  void sample_idle_heap() {
    if (phase_ != Phase::Idle || await_lin_ || link_open_) return;
    command_started_ = millis();
    mark_lin_counters_();
    sample_("idle", command_started_);
  }

 private:
  enum class Pilot { Inactive, Pending, Already, NotSent, Confirmed, Unknown };
  enum class Phase { Idle, Connecting, Authenticating, ToggleWrite, Hold, IdleWrite, Closing };
  static constexpr const char *TAG = "awning_ble_test";
  static constexpr std::array<uint8_t, 16> TOGGLE_FRAME{
      0x55, 0x1D, 0x10, 0x0B, 0x00, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x73};
  static constexpr std::array<uint8_t, 16> IDLE_FRAME{
      0x55, 0x1D, 0x10, 0x0B, 0x00, 0x3F, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x34};

  bool fresh_outputs_(uint32_t now) const {
    const auto &outputs = precision_plex::coach_state().outputs;
    return outputs.valid && now - outputs.last_seen_ms < 3000;
  }

  bool bond_saved_() {
    int count = esp_ble_get_bond_device_num();
    if (count <= 0) return false;
    std::vector<esp_ble_bond_dev_t> devices(count);
    if (esp_ble_get_bond_device_list(&count, devices.data()) != ESP_OK) return false;
    return std::any_of(devices.begin(), devices.begin() + count,
                       [this](auto &device) { return parent()->check_addr(device.bd_addr); });
  }

  void services_ready_(esp_gatt_status_t status, esp_service_source_t source) {
    if (status != ESP_GATT_OK) {
      ESP_LOGW(TAG, "GATT service discovery failed, status 0x%02X", status);
      close_();
      return;
    }
    using esphome::esp32_ble::ESPBTUUID;
    const auto service = ESPBTUUID::from_raw("00726f62-6f74-7061-6a61-6d61732e6361");
    const auto control = ESPBTUUID::from_raw("03726f62-6f74-7061-6a61-6d61732e6361");
    const auto *characteristic = parent()->get_characteristic(service, control);
    if (characteristic == nullptr || !(characteristic->properties & ESP_GATT_CHAR_PROP_BIT_WRITE)) {
      ESP_LOGW(TAG, "Wireless TP did not expose a write-with-response control characteristic");
      close_();
      return;
    }
    control_handle_ = characteristic->handle;
    const char *origin = "unknown";
    if (source == ESP_GATT_SERVICE_FROM_NVS_FLASH) origin = "NVS flash cache";
    if (source == ESP_GATT_SERVICE_FROM_REMOTE_DEVICE) origin = "remote discovery";
    ESP_LOGI(TAG, "GATT service source: %s", origin);
    sample_("GATT ready", millis());
    phase_ = Phase::Authenticating;
    if (parent()->is_paired()) {
      authenticated_();
    } else if (parent()->pair() != ESP_OK) {
      ESP_LOGW(TAG, "Could not start BLE encryption");
      close_();
    }
  }

  void authenticated_() {
    sample_("authenticated", millis());
    if (pairing_) {
      ESP_LOGI(TAG, "Pairing session authenticated; next test requires the saved bond");
      close_();
      return;
    }
    if (!fresh_outputs_(millis())) {
      ESP_LOGW(TAG, "LIN PID32 went stale before the toggle");
      close_();
      return;
    }
    const auto &outputs = precision_plex::coach_state().outputs;
    if (pilot_ == Pilot::Pending && outputs.awning_light == desired_) {
      pilot_already_ = true;
      close_();
      return;
    }
    starting_revision_ = outputs.revision;
    starting_light_ = outputs.awning_light;
    command_sent_ = millis();
    phase_ = Phase::ToggleWrite;
    await_lin_ = write_(TOGGLE_FRAME);
    toggle_queued_ = await_lin_;
  }

  bool write_(const std::array<uint8_t, 16> &value) {
    const auto result = esp_ble_gattc_write_char(
        parent()->get_gattc_if(), parent()->get_conn_id(), control_handle_, value.size(),
        const_cast<uint8_t *>(value.data()), ESP_GATT_WRITE_TYPE_RSP, ESP_GATT_AUTH_REQ_NONE);
    if (result == ESP_OK) return true;
    ESP_LOGW(TAG, "Could not queue characteristic write: %s", esp_err_to_name(result));
    close_();
    return false;
  }

  void write_completed_(esp_gatt_status_t status) {
    if (phase_ != Phase::ToggleWrite && phase_ != Phase::IdleWrite) return;
    if (status != ESP_GATT_OK) {
      ESP_LOGW(TAG, "Characteristic write rejected, status 0x%02X", status);
      close_();
    } else if (phase_ == Phase::ToggleWrite) {
      hold_started_ = millis();
      sample_("toggle acknowledged", hold_started_);
      phase_ = Phase::Hold;
    } else {
      idle_acknowledged_ = true;
      sample_("idle acknowledged", millis());
      close_();
    }
  }

  void close_() {
    phase_ = Phase::Closing;
    parent()->set_enabled(false);
  }

  void reset_() {
    parent()->set_enabled(false);
    phase_ = Phase::Idle;
  }

  void mark_lin_counters_() {
    const auto &lin = precision_plex::coach_state();
    start_packets_ = lin.packets_total;
    start_bad_packets_ = lin.bad_packets_total;
  }

  static unsigned long frame_age_(uint32_t now, uint32_t received) {
    const auto age = static_cast<int32_t>(now - received);
    return age > 0 ? static_cast<unsigned long>(age) : 0UL;
  }

  void sample_(const char *event, uint32_t now) const {
    constexpr uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    const auto &lin = precision_plex::coach_state();
    ESP_LOGI(TAG, "%s +%lu ms | internal heap free=%u low=%u largest=%u | LIN age=%lu ms PID32 age=%lu ms packets=+%lu bad=+%lu",
             event, static_cast<unsigned long>(now - command_started_),
             static_cast<unsigned>(heap_caps_get_free_size(caps)),
             static_cast<unsigned>(heap_caps_get_minimum_free_size(caps)),
             static_cast<unsigned>(heap_caps_get_largest_free_block(caps)),
             frame_age_(now, lin.last_frame_ms),
             frame_age_(now, lin.outputs.last_seen_ms),
             static_cast<unsigned long>(lin.packets_total - start_packets_),
             static_cast<unsigned long>(lin.bad_packets_total - start_bad_packets_));
  }

  Pilot pilot_{Pilot::Inactive};
  bool desired_{false};
  bool pilot_already_{false};
  bool toggle_queued_{false};
  bool lin_confirmed_{false};
  bool idle_acknowledged_{false};
  esphome::binary_sensor::BinarySensor *connection_{nullptr};
  Phase phase_{Phase::Idle};
  uint16_t control_handle_{0};
  uint32_t command_started_{0};
  uint32_t command_sent_{0};
  uint32_t hold_started_{0};
  uint32_t starting_revision_{0};
  uint32_t start_packets_{0};
  uint32_t start_bad_packets_{0};
  esphome::wireless_tp_advertisement::Watcher *advertisements_{nullptr};
  bool reuse_advertisement_{false};
  bool recent_attempt_{false};
  bool pairing_{false};
  bool logged_connect_start_{false};
  bool link_open_{false};
  bool starting_light_{false};
  bool await_lin_{false};
};

inline AwningTest awning;

}  // namespace bridge_ble_test
