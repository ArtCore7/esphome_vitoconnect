/*
  optolink.cpp - Connect Viessmann heating devices via Optolink to ESPhome

  Copyright (C) 2023  Philipp Danner

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "vitoconnect.h"

namespace esphome {
namespace vitoconnect {

static const char *TAG = "vitoconnect";

void VitoConnect::setup() {

    this->check_uart_settings(4800, 2, uart::UART_CONFIG_PARITY_EVEN, 8);

    ESP_LOGD(TAG, "Starting optolink with protocol: %s", this->protocol.c_str());
    if (this->protocol.compare("P300") == 0) {
        _optolink = new OptolinkP300(this);
    } else if (this->protocol.compare("KW") == 0) {
        _optolink = new OptolinkKW(this);
    } else if (this->protocol.compare("GWG") == 0) {
        _optolink = new OptolinkGWG(this);
    } else {
      ESP_LOGW(TAG, "Unknown protocol.");
    }

    // optimize datapoint list
    _datapoints.shrink_to_fit();

    if (_optolink) {

      // add onData and onError callbacks
      _optolink->onData(&VitoConnect::_onData);
      _optolink->onError(&VitoConnect::_onError);
      
      // set initial state
      _optolink->begin();

    } else {
      ESP_LOGW(TAG, "Not able to initialize VitoConnect");
    }
}

void VitoConnect::register_datapoint(Datapoint *datapoint) {
    ESP_LOGD(TAG, "Adding datapoint with address %x and length %d", datapoint->getAddress(), datapoint->getLength());
    this->_datapoints.push_back(datapoint);
}

void VitoConnect::loop() {
    if (!_optolink) return;
    _optolink->loop();
    // Local extension: high frequency loop only while requests are pending.
    // start()/stop() are idempotent, so calling them every loop is cheap.
    if (_optolink->queue_size() > 0) {
      high_freq_.start();
    } else {
      high_freq_.stop();
    }
}

void VitoConnect::update() {
  // This will be called every "update_interval" milliseconds.
  ESP_LOGD(TAG, "Schedule sensor update");
  
  if (!_optolink) return;
  // Local extension: datapoints with poll_every > 1 are only read every n-th cycle.
  // Cycle 0 (first cycle after boot) reads everything.
  const uint32_t cycle = this->_cycle++;
  for (Datapoint* dp : this->_datapoints) {
      if (dp->getPollEvery() > 1 && (cycle % dp->getPollEvery()) != 0) continue;
      CbArg* arg = new CbArg(this, dp);   
      if (_optolink->read(dp->getAddress(), dp->getLength(), reinterpret_cast<void*>(arg))) {
      } else {
          delete arg;
      }
  }
}

bool VitoConnect::write_datapoint(Datapoint *dp, const uint8_t *data, uint8_t length) {
  if (_optolink == nullptr || dp == nullptr) {
    ESP_LOGW(TAG, "Write rejected: optolink not initialized");
    return false;
  }
  if (length == 0 || length != dp->getLength() || length > MAX_DP_LENGTH) {
    ESP_LOGW(TAG, "Write rejected for address %04X: length %d does not match datapoint length %d",
             dp->getAddress(), length, dp->getLength());
    return false;
  }
  // Optolink::write copies the bytes, a local copy keeps the API const-correct.
  uint8_t buffer[MAX_DP_LENGTH];
  memcpy(buffer, data, length);
  CbArg* arg = new CbArg(this, dp, true);
  if (_optolink->write(dp->getAddress(), length, buffer, reinterpret_cast<void*>(arg))) {
    ESP_LOGI(TAG, "Write queued: address %04X, length %d, first byte %02X", dp->getAddress(), length, buffer[0]);
    return true;
  }
  delete arg;
  ESP_LOGW(TAG, "Write for address %04X not queued (queue full)", dp->getAddress());
  return false;
}

void VitoConnect::_onData(uint8_t* data, uint8_t len, void* arg) {
  CbArg* cbArg = reinterpret_cast<CbArg*>(arg);
  if (cbArg->is_write) {
    // KW and P300 only answer with an acknowledge to a write request.
    // Do not decode it as a value. Read the datapoint back instead.
    if (len >= 1 && data[0] == 0x00) {
      ESP_LOGI(TAG, "Write acknowledged: address %04X", cbArg->dp->getAddress());
    } else {
      ESP_LOGW(TAG, "Write for address %04X answered with %02X (length %d), reading back",
               cbArg->dp->getAddress(), len >= 1 ? data[0] : 0xFF, len);
    }
    CbArg* readBack = new CbArg(cbArg->v, cbArg->dp, false);
    if (cbArg->v->_optolink == nullptr ||
        !cbArg->v->_optolink->read(cbArg->dp->getAddress(), cbArg->dp->getLength(), reinterpret_cast<void*>(readBack),
                                   true)) {
      delete readBack;
    }
  } else {
    cbArg->dp->decode(data, len, cbArg->dp);
  }
  delete cbArg;
}

void VitoConnect::_onError(uint8_t error, void* arg) {
  ESP_LOGD(TAG, "Error received: %d", error);
  CbArg* cbArg = reinterpret_cast<CbArg*>(arg);
  if (cbArg->is_write) {
    ESP_LOGW(TAG, "Write for address %04X failed with error %d", cbArg->dp->getAddress(), error);
  }
  if (cbArg->v->_onErrorCb) cbArg->v->_onErrorCb(error, cbArg->dp);
  delete cbArg;
}

}  // namespace vitoconnect
}  // namespace esphome
