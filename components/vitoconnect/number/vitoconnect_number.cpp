#include "vitoconnect_number.h"
#include "esphome/core/log.h"

#include <cmath>

namespace esphome {
namespace vitoconnect {

static const char *const TAG = "vitoconnect.number";

void OPTOLINKNumber::decode(uint8_t *data, uint8_t length, Datapoint *dp) {
  if (length < this->_length) {
    ESP_LOGW(TAG, "%04X: received %d bytes, expected %d", this->_address, length, this->_length);
    return;
  }
  float raw;
  if (this->_length == 1) {
    raw = (float) data[0];  // unsigned byte, e.g. temperature in whole degrees
  } else if (this->_length == 2) {
    raw = (float) (int16_t) (data[1] << 8 | data[0]);  // signed, little endian
  } else {
    ESP_LOGW(TAG, "%04X: unsupported length %d", this->_address, this->_length);
    return;
  }
  this->publish_state(raw * this->multiplier_);
}

void OPTOLINKNumber::control(float value) {
  if (this->parent_ == nullptr) {
    ESP_LOGE(TAG, "%04X: no parent set", this->_address);
    return;
  }
  // number::Number already clamps to min/max from the YAML before calling control().
  const float scaled = std::round(value / this->multiplier_);
  uint8_t raw[2] = {0, 0};
  if (this->_length == 1) {
    if (scaled < 0.0f || scaled > 255.0f) {
      ESP_LOGW(TAG, "%04X: value %.2f out of range for 1 byte", this->_address, value);
      return;
    }
    raw[0] = (uint8_t) scaled;
  } else if (this->_length == 2) {
    if (scaled < -32768.0f || scaled > 32767.0f) {
      ESP_LOGW(TAG, "%04X: value %.2f out of range for 2 bytes", this->_address, value);
      return;
    }
    const int16_t v = (int16_t) scaled;
    raw[0] = (uint8_t) (v & 0xFF);
    raw[1] = (uint8_t) ((v >> 8) & 0xFF);
  } else {
    ESP_LOGW(TAG, "%04X: unsupported length %d", this->_address, this->_length);
    return;
  }
  ESP_LOGI(TAG, "%04X: writing %.2f", this->_address, value);
  // No optimistic publish: the entity updates after the controller has been read back.
  this->parent_->write_datapoint(this, raw, this->_length);
}

}  // namespace vitoconnect
}  // namespace esphome
