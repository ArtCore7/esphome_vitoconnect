"""Local extension: writable numeric datapoints for vitoconnect."""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number
from esphome.const import (
    CONF_ADDRESS,
    CONF_LENGTH,
    CONF_MAX_VALUE,
    CONF_MIN_VALUE,
    CONF_MULTIPLY,
    CONF_STEP,
)

from .. import (
    CONF_POLL_EVERY,
    CONF_VITOCONNECT_ID,
    POLL_EVERY_SCHEMA,
    VitoConnect,
    vitoconnect_ns,
)

DEPENDENCIES = ["vitoconnect"]

OPTOLINKNumber = vitoconnect_ns.class_("OPTOLINKNumber", number.Number)


def _validate_range(config):
    if config[CONF_MIN_VALUE] >= config[CONF_MAX_VALUE]:
        raise cv.Invalid("min_value must be smaller than max_value")
    return config


CONFIG_SCHEMA = cv.All(
    number.number_schema(OPTOLINKNumber)
    .extend(
        {
            cv.GenerateID(CONF_VITOCONNECT_ID): cv.use_id(VitoConnect),
            cv.Required(CONF_ADDRESS): cv.uint16_t,
            cv.Optional(CONF_POLL_EVERY, default=1): POLL_EVERY_SCHEMA,
            cv.Required(CONF_LENGTH): cv.one_of(1, 2, int=True),
            # Required on purpose: a writable datapoint needs explicit safe limits.
            cv.Required(CONF_MIN_VALUE): cv.float_,
            cv.Required(CONF_MAX_VALUE): cv.float_,
            cv.Optional(CONF_STEP, default=1.0): cv.positive_float,
            # Factor from raw value to displayed value (e.g. 0.1 for 2-byte temperatures).
            cv.Optional(CONF_MULTIPLY, default=1.0): cv.positive_float,
        }
    ),
    _validate_range,
)


async def to_code(config):
    var = await number.new_number(
        config,
        min_value=config[CONF_MIN_VALUE],
        max_value=config[CONF_MAX_VALUE],
        step=config[CONF_STEP],
    )
    cg.add(var.setAddress(config[CONF_ADDRESS]))
    cg.add(var.setLength(config[CONF_LENGTH]))
    cg.add(var.set_multiplier(config[CONF_MULTIPLY]))

    cg.add(var.setPollEvery(config[CONF_POLL_EVERY]))
    hub = await cg.get_variable(config[CONF_VITOCONNECT_ID])
    cg.add(var.set_parent(hub))
    cg.add(hub.register_datapoint(var))
