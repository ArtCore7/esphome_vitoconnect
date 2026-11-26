#include "vitoconnect_switch.h"
#include "esphome/core/log.h"

namespace esphome {
namespace vitoconnect {

static const char *const TAG = "vitoconnect.switch";

void OPTOLINKSwitch::decode(uint8_t *data, uint8_t length, Datapoint *dp) {
  if (length < 1) {
    ESP_LOGW(TAG, "%04X: empty answer", this->_address);
    return;
  }
  // Everything other than the configured off value counts as "on".
  this->publish_state(data[0] != this->off_value_);
}

void OPTOLINKSwitch::write_state(bool state) {
  if (this->parent_ == nullptr) {
    ESP_LOGE(TAG, "%04X: no parent set", this->_address);
    return;
  }
  uint8_t raw = state ? this->on_value_ : this->off_value_;
  ESP_LOGI(TAG, "%04X: writing %s (%02X)", this->_address, state ? "ON" : "OFF", raw);
  // No optimistic publish: the entity updates after the controller has been read back.
  this->parent_->write_datapoint(this, &raw, 1);
}

}  // namespace vitoconnect
}  // namespace esphome
