"""Record recent Wireless TP advertisements from ESPHome's passive scanner."""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import esp32_ble
from esphome.const import CONF_ID, CONF_MAC_ADDRESS

DEPENDENCIES = ["esp32_ble"]

watcher_ns = cg.esphome_ns.namespace("wireless_tp_advertisement")
Watcher = watcher_ns.class_("Watcher")

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(Watcher),
        cv.GenerateID(esp32_ble.CONF_BLE_ID): cv.use_id(esp32_ble.ESP32BLE),
        cv.Required(CONF_MAC_ADDRESS): cv.mac_address,
    }
)


async def to_code(config):
    watcher = cg.new_Pvariable(config[CONF_ID], config[CONF_MAC_ADDRESS].as_hex)
    ble = await cg.get_variable(config[esp32_ble.CONF_BLE_ID])
    esp32_ble.register_gap_scan_event_handler(ble, watcher)
