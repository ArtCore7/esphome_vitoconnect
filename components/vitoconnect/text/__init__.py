"""Local extension: weekday time programs (8 bytes) for vitoconnect.

Text format: "05:30-08:00 16:00-22:30" (max. 4 periods, 10-minute grid) or "aus".
"""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text
from esphome.const import CONF_ADDRESS

from .. import (
    CONF_POLL_EVERY,
    CONF_VITOCONNECT_ID,
    POLL_EVERY_SCHEMA,
    VitoConnect,
    vitoconnect_ns,
)

DEPENDENCIES = ["vitoconnect"]

CONF_ALLOW_EMPTY = "allow_empty"

OPTOLINKTimer = vitoconnect_ns.class_("OPTOLINKTimer", text.Text)

CONFIG_SCHEMA = text.text_schema(OPTOLINKTimer, mode="TEXT").extend(
    {
        cv.GenerateID(CONF_VITOCONNECT_ID): cv.use_id(VitoConnect),
        cv.Required(CONF_ADDRESS): cv.uint16_t,
        cv.Optional(CONF_POLL_EVERY, default=1): POLL_EVERY_SCHEMA,
        # "aus" (no switching times at all) must be allowed explicitly,
        # e.g. not for the heating circuit by accident.
        cv.Optional(CONF_ALLOW_EMPTY, default=False): cv.boolean,
    }
)


async def to_code(config):
    # Longest valid text: 4 x "HH:MM-HH:MM" + 3 spaces = 47 characters.
    var = await text.new_text(config, min_length=1, max_length=60)
    cg.add(var.setAddress(config[CONF_ADDRESS]))
    cg.add(var.setLength(8))
    cg.add(var.set_allow_empty(config[CONF_ALLOW_EMPTY]))
    cg.add(var.setPollEvery(config[CONF_POLL_EVERY]))

    hub = await cg.get_variable(config[CONF_VITOCONNECT_ID])
    cg.add(var.set_parent(hub))
    cg.add(hub.register_datapoint(var))
