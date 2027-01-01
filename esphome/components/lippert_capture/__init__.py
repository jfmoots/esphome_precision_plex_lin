import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components.esp32 import include_builtin_idf_component
from esphome.const import CONF_ID

DEPENDENCIES = ["esp32", "precision_plex_lin"]
Capture = cg.esphome_ns.namespace("lippert_capture").class_("Capture", cg.Component)
MACS = ("sofa_mac", "wardrobe_mac", "bedroom_mac")


def validate_macs(config):
    ids = [str(config[k]) for k in MACS if k in config]
    if len(set(ids)) != len(ids) or (config["acknowledge"] and len(ids) != 3):
        raise cv.Invalid("ACK mode requires three distinct slide MAC addresses")
    return config


CONFIG_SCHEMA = cv.All(cv.Schema({
    **{cv.Optional(k): cv.mac_address for k in MACS},
    cv.GenerateID(): cv.declare_id(Capture),
    cv.Optional("acknowledge", default=False): cv.boolean,
}).extend(cv.COMPONENT_SCHEMA), validate_macs)


async def to_code(config):
    include_builtin_idf_component("driver")
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_acknowledge(config["acknowledge"]))
    for key in MACS:
        if key in config:
            cg.add(getattr(var, "set_" + key)(config[key].as_hex))
