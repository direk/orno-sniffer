import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import sensor
from esphome.const import (
    CONF_ID, CONF_VOLTAGE, CONF_POWER, DEVICE_CLASS_VOLTAGE,
    DEVICE_CLASS_POWER, STATE_CLASS_MEASUREMENT, UNIT_VOLT, UNIT_WATT,
)

DEPENDENCIES = ["esp8266"]
ns = cg.esphome_ns.namespace("orno_sniffer")
OrnoSniffer = ns.class_("OrnoSniffer", cg.PollingComponent)

def timings(config):
    if config["sync_us"] >= config["gap_us"]:
        raise cv.Invalid("sync_us must be less than gap_us")
    if config["data_pin"] == config["clock_pin"]:
        raise cv.Invalid("data_pin and clock_pin must use different GPIOs")
    return config

def input_pin(value):
    number = pins.internal_gpio_input_pin_number(value)
    if number > 15:
        raise cv.Invalid("ORNO sniffer requires GPIO0..15; GPIO16 cannot interrupt")
    if 6 <= number <= 11:
        raise cv.Invalid("GPIO6..11 are reserved for the ESP8266 flash interface")
    return number

CONFIG_SCHEMA = cv.All(cv.Schema({
    cv.GenerateID(): cv.declare_id(OrnoSniffer),
    cv.Optional("data_pin", default=5): input_pin,
    cv.Optional("clock_pin", default=4): input_pin,
    cv.Required(CONF_VOLTAGE): sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT, accuracy_decimals=1,
        device_class=DEVICE_CLASS_VOLTAGE, state_class=STATE_CLASS_MEASUREMENT),
    cv.Required(CONF_POWER): sensor.sensor_schema(
        unit_of_measurement=UNIT_WATT, accuracy_decimals=1,
        device_class=DEVICE_CLASS_POWER, state_class=STATE_CLASS_MEASUREMENT),
    cv.Optional("clock_inverted", default=False): cv.boolean,
    cv.Optional("data_inverted", default=False): cv.boolean,
    cv.Optional("invert_power_bytes", default=False): cv.boolean,
    cv.Optional("validate_status", default=True): cv.boolean,
    cv.Optional("minimum_packets", default=60): cv.int_range(min=3, max=1000),
    cv.Optional("sync_us", default=1000): cv.int_range(min=100, max=10000),
    cv.Optional("gap_us", default=10000): cv.int_range(min=1000, max=100000),
    cv.Optional("stale_after", default="15s"): cv.positive_time_period_milliseconds,
    cv.Optional("voltage_scale", default=1.0): cv.positive_float,
    cv.Optional("power_scale", default=1.0): cv.positive_float,
}).extend(cv.polling_component_schema("5s")), timings)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    for key in (CONF_VOLTAGE, CONF_POWER):
        sens = await sensor.new_sensor(config[key])
        cg.add(getattr(var, f"set_{key}_sensor")(sens))
    for key in ("data_pin", "clock_pin", "clock_inverted", "data_inverted", "invert_power_bytes",
                "validate_status", "minimum_packets", "sync_us", "gap_us",
                "voltage_scale", "power_scale"):
        cg.add(getattr(var, f"set_{key}")(config[key]))
    cg.add(var.set_stale_after(config["stale_after"].total_milliseconds))
