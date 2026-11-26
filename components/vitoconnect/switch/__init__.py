"""Local extension: writable on/off datapoints for vitoconnect."""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import switch
from esphome.const import CONF_ADDRESS

from .. import (
    CONF_POLL_EVERY,
    CONF_VITOCONNECT_ID,
    POLL_EVERY_SCHEMA,
    VitoConnect,
    vitoconnect_ns,
)

DEPENDENCIES = ["vitoconnect"]

CONF_ON_VALUE = "on_value"
CONF_OFF_VALUE = "off_value"

OPTOLINKSwitch = vitoconnect_ns.class_("OPTOLINKSwitch", switch.Switch)


def _validate_values(config):
    if config[CONF_ON_VALUE] == config[CONF_OFF_VALUE]:
        raise cv.Invalid("on_value and off_value must differ")
    return config


CONFIG_SCHEMA = cv.All(
    # DISABLED: never write to the controller when the ESP boots.
    switch.switch_schema(OPTOLINKSwitch, default_restore_mode="DISABLED").extend(
        {
            cv.GenerateID(CONF_VITOCONNECT_ID): cv.use_id(VitoConnect),
            cv.Required(CONF_ADDRESS): cv.uint16_t,
            cv.Optional(CONF_POLL_EVERY, default=1): POLL_EVERY_SCHEMA,
            cv.Optional(CONF_ON_VALUE, default=1): cv.uint8_t,
            cv.Optional(CONF_OFF_VALUE, default=0): cv.uint8_t,
        }
    ),
    _validate_values,
)


async def to_code(config):
    var = await switch.new_switch(config)
    cg.add(var.setAddress(config[CONF_ADDRESS]))
    cg.add(var.setLength(1))
    cg.add(var.set_on_value(config[CONF_ON_VALUE]))
    cg.add(var.set_off_value(config[CONF_OFF_VALUE]))

    cg.add(var.setPollEvery(config[CONF_POLL_EVERY]))
    hub = await cg.get_variable(config[CONF_VITOCONNECT_ID])
    cg.add(var.set_parent(hub))
    cg.add(hub.register_datapoint(var))
