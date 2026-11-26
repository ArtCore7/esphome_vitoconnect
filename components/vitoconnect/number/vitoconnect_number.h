#pragma once

// Local extension: writable numeric datapoint (e.g. Partytemperatur 0x2308).

#include "esphome/components/number/number.h"
#include "../vitoconnect.h"
#include "../vitoconnect_datapoint.h"

namespace esphome {
namespace vitoconnect {

class OPTOLINKNumber : public number::Number, public Datapoint {
 public:
  void set_parent(VitoConnect *parent) { this->parent_ = parent; }
  void set_multiplier(float multiplier) { this->multiplier_ = multiplier; }

  // Value read from the controller (regular polling and read-back after write).
  void decode(uint8_t *data, uint8_t length, Datapoint *dp = nullptr) override;

 protected:
  // Called by Home Assistant when the user sets a new value.
  void control(float value) override;

  VitoConnect *parent_{nullptr};
  float multiplier_{1.0f};
};

}  // namespace vitoconnect
}  // namespace esphome
