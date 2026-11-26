#pragma once

// Local extension: writable on/off datapoint (e.g. Partybetrieb 0x2303).

#include "esphome/components/switch/switch.h"
#include "../vitoconnect.h"
#include "../vitoconnect_datapoint.h"

namespace esphome {
namespace vitoconnect {

class OPTOLINKSwitch : public switch_::Switch, public Datapoint {
 public:
  void set_parent(VitoConnect *parent) { this->parent_ = parent; }
  void set_on_value(uint8_t value) { this->on_value_ = value; }
  void set_off_value(uint8_t value) { this->off_value_ = value; }

  // Value read from the controller (regular polling and read-back after write).
  void decode(uint8_t *data, uint8_t length, Datapoint *dp = nullptr) override;

 protected:
  // Called by Home Assistant (and only by restore modes other than DISABLED at boot).
  void write_state(bool state) override;

  VitoConnect *parent_{nullptr};
  uint8_t on_value_{1};
  uint8_t off_value_{0};
};

}  // namespace vitoconnect
}  // namespace esphome
