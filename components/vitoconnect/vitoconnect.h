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

#pragma once

#include "esphome/core/component.h"
#include "esphome/core/helpers.h"  // HighFrequencyLoopRequester
#include "esphome/components/uart/uart.h"
#include "esphome/components/uart/uart_component.h"
#include "esphome/components/sensor/sensor.h"
// #include "vitoconnect_DP.h"
#include "vitoconnect_optolink.h"
#include "vitoconnect_optolinkP300.h"
#include "vitoconnect_optolinkKW.h"
#include "vitoconnect_optolinkGWG.h"
#include "vitoconnect_datapoint.h"

using namespace std;

namespace esphome {
namespace vitoconnect {

/**
 * @brief VitoConnect manages the esphome components, their datapoints and optolink to your Viessmann device.
 * 
 */
class VitoConnect : public uart::UARTDevice, public PollingComponent {
  public:

    VitoConnect() : PollingComponent(0) {}
    
    void setup() override;
    void loop() override;
    void update() override;

    void set_protocol(std::string protocol) { this->protocol = protocol; }
    void register_datapoint(Datapoint *datapoint);

    void onData(std::function<void(const uint8_t* data, uint8_t length, Datapoint* dp)> callback);
    void onError(std::function<void(uint8_t, Datapoint*)> callback);

    /**
     * @brief Enqueue a write request for a datapoint (local extension).
     *
     * The raw bytes are copied, so `data` may go out of scope afterwards.
     * After the controller acknowledges the write, the datapoint is read
     * back once, so the entity shows the value the controller really holds.
     *
     * @param dp Datapoint to write (address is taken from the datapoint).
     * @param data Raw bytes in controller byte order (little endian).
     * @param length Number of bytes, must match the datapoint length.
     * @return true Request was queued.
     * @return false Not queued (no optolink, wrong length or queue full).
     */
    bool write_datapoint(Datapoint *dp, const uint8_t *data, uint8_t length);

    /**
     * @brief Enqueue a datapoint for writing.
     * 
     * The onData callback will be launched on success.
     * 
     * @tparam D Type of datapoint (inherited from class `Datapoint`)
     * @tparam T Type of the value to be written
     * @param datapoint Datapoint to be read, passed by reference.
     * @param value Value to be written
     * @return true Enqueueing was successful
     * @return false Enqueueing failed (eg. queue full)
     */
    // template<class D, typename T>
    // bool write(D& datapoint, T value);  // NOLINT todo: make it a const ref or pointer?

  protected:
    // Local extension: run loop() without pause while requests are pending.
    // Since ESPHome 2026.5.0 loop() runs strictly every loop_interval (16 ms).
    // The KW protocol may only send a follow-up request without waiting for the
    // next 0x05 sync (~2 s) within 10 ms after the previous answer.
    HighFrequencyLoopRequester high_freq_;

  private:
    Optolink* _optolink{nullptr};
    std::vector<Datapoint*> _datapoints;
    std::string protocol;
    struct CbArg {
      CbArg(VitoConnect* vw, Datapoint* d, bool w = false) :
        v(vw),
        dp(d),
        is_write(w) {}
      VitoConnect* v;
      Datapoint* dp;
      bool is_write;  // true: answer is only the write ACK, not a value
    };
    static void _onData(uint8_t* data, uint8_t len, void* arg);
    static void _onError(uint8_t error, void* arg);

    std::function<void(uint8_t, Datapoint*)> _onErrorCb;
    uint32_t _cycle{0};  // polling cycle counter for poll_every
};

}  // namespace vitoconnect
}  // namespace esphome
