#pragma once

// Local extension: time program of one weekday (8 bytes = 4 on/off pairs).
// Byte encoding (openv, unit CT): hour * 8 + minute / 10, 0xFF = unused.
// Text format: "05:30-08:00 16:00-22:30" or "aus" (no switching times).

#include <string>

#include "esphome/components/text/text.h"
#include "../vitoconnect.h"
#include "../vitoconnect_datapoint.h"

namespace esphome {
namespace vitoconnect {

static const uint8_t TIMER_BYTES = 8;

class OPTOLINKTimer : public text::Text, public Datapoint {
 public:
  void set_parent(VitoConnect *parent) { this->parent_ = parent; }
  void set_allow_empty(bool allow) { this->allow_empty_ = allow; }

  // Value read from the controller (regular polling and read-back after write).
  void decode(uint8_t *data, uint8_t length, Datapoint *dp = nullptr) override;

  // Helpers, public for readability of the implementation.
  static std::string format_timer(const uint8_t *data);
  static bool parse_timer(const std::string &value, uint8_t *out, std::string &error);

 protected:
  // Called by Home Assistant when the user enters a new program.
  void control(const std::string &value) override;

  VitoConnect *parent_{nullptr};
  bool allow_empty_{false};
};

}  // namespace vitoconnect
}  // namespace esphome
