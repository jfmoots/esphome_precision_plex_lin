#pragma once

#include "esphome/components/esp32_ble/ble.h"
#include "esphome/core/hal.h"

namespace esphome::wireless_tp_advertisement {

class Watcher {
 public:
  explicit Watcher(uint64_t address) : address_(address) {}

  void gap_scan_event_handler(const esp32_ble::BLEScanResult &result) {
    if (result.search_evt != ESP_GAP_SEARCH_INQ_RES_EVT ||
        esp32_ble::ble_addr_to_uint64(result.bda) != address_) return;
    last_seen_ = millis();
    address_type_ = static_cast<esp_ble_addr_type_t>(result.ble_addr_type);
    rssi_ = result.rssi;
    seen_ = true;
  }

  bool recent(uint32_t now) const { return seen_ && now - last_seen_ <= 5000; }
  uint32_t age(uint32_t now) const { return now - last_seen_; }
  esp_ble_addr_type_t address_type() const { return address_type_; }
  int rssi() const { return rssi_; }

 private:
  uint64_t address_;
  uint32_t last_seen_{0};
  esp_ble_addr_type_t address_type_{BLE_ADDR_TYPE_PUBLIC};
  int8_t rssi_{0};
  bool seen_{false};
};

}  // namespace esphome::wireless_tp_advertisement
