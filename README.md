# Vitoconnect for ESPHome

Integration of Viessmann Optolink protocols [GWG], KW and P300 into [ESPHome]. This component is named after the cloud reading unit of Viessmann: Vitoconnect.

> **Fork notice:** This is a fork of [dannerph/esphome_vitoconnect](https://github.com/dannerph/esphome_vitoconnect)
> with **write support** (number, switch, time programs), per-datapoint polling intervals and
> bug fixes. Reading works exactly as upstream. See [Fork additions](#fork-additions) and the
> tested example for a **Vitotronic 150 KB1** in [example-kb1.yaml](example-kb1.yaml).
> Change log: [CHANGES-FORK.md](CHANGES-FORK.md).

## Fork additions

```yaml
external_components:
  - source: github://ArtCore7/esphome_vitoconnect@master
    components: [vitoconnect]
```

### Writable datapoints

All writable platforms work the same way:

- A write request jumps the polling queue (it is placed behind the request currently on the wire
  and behind other waiting write requests, so several writes are sent in the order they were made).
- After the controller acknowledges the write, the datapoint is read back. The entity in Home
  Assistant shows the value the controller really holds. Nothing is published optimistically.
- Nothing is written at boot. Switches default to `restore_mode: DISABLED`.

| Platform | Use | Options |
|---|---|---|
| `number` | 1 or 2 byte values, e.g. set temperatures | `address`, `length` (1 or 2), `min_value`, `max_value` (both required), `step`, `multiply` |
| `switch` | 1 byte on/off values, e.g. party mode | `address`, `on_value` (default 1), `off_value` (default 0) |
| `text` | weekday time programs (8 bytes, 4 on/off pairs) | `address`, `allow_empty` (default `false`) |

Time programs are shown and entered as `05:30-08:00 16:00-22:30` (max. 4 periods, 10-minute
grid, ascending, no overlap) or `aus` (no switching times, only with `allow_empty: true`).
Invalid input is rejected in the ESP and not written. Encoding: one byte per time,
`hour * 8 + minute / 10`, `0xFF` = unused (see openv issue #384).

```yaml
number:
  - platform: vitoconnect
    name: "Partytemperatur"
    address: 0x2308
    length: 1
    min_value: 10
    max_value: 30
    unit_of_measurement: "°C"

switch:
  - platform: vitoconnect
    name: "Partybetrieb"
    address: 0x2303

text:
  - platform: vitoconnect
    name: "Zeitprogramm Warmwasser Mo"
    address: 0x2100
    poll_every: 60
```

Not every address that the controller acknowledges is actually taken over. On a KB1 the
circulation pump output (0x0846) is acknowledged but stays on (the controller drives it itself).
Always check the read-back value after a first write.

### Polling only every n-th cycle

All platforms (`sensor`, `binary_sensor`, `number`, `switch`, `text`) accept `poll_every`
(default 1). A datapoint with `poll_every: 10` is read only in every 10th polling cycle. The first
cycle after boot reads everything. This keeps the KW protocol (about 3 s per request) responsive.

### Example: Vitotronic 150 KB1 (ID 2092, KW)

[example-kb1.yaml](example-kb1.yaml) is a complete, tested configuration for a KB1 with one heating
circuit without mixer and a hot water tank: temperatures, burner, set points, status values,
party mode (switch + number) and the time programs for heating and hot water (Mon to Sun).

## Usage (upstream)

For usage, simply add the following to your config file. Example: V200WO1.
Address, length and post processing can be retrieved from <https://github.com/openv/openv/wiki/Adressen>. Length of 2 bytes is by default interpreted as int16, 4 bytes as uint32. Both values are then converted to float.

```yaml
external_components:
  - source: github://dannerph/esphome_vitoconnect

esphome:
  name: viessmann-reader
  friendly_name: vitoconnect

esp32:
  board: esp32doit-devkit-v1

# esp8266:
  # board: nodemcuv2

uart:
  - id: uart_vitoconnect
    rx_pin: GPIO16              # ESP32 RX2
    tx_pin: GPIO17              # ESP32 TX2
    #rx_pin: GPIO03             # ESP8266 RX
    #tx_pin: GPIO01             # ESP8266 TX
    baud_rate: 4800
    data_bits: 8
    parity: EVEN
    stop_bits: 2
    # debug:
    #   direction: BOTH
    #   dummy_receiver: false
    #   after:
    #     delimiter: [0x06]
    #   sequence:
    #     - lambda: UARTDebug::log_hex(direction, bytes, ':');

vitoconnect:
  uart_id: uart_vitoconnect
  protocol: P300                # set protocol to GWG, KW or P300
  update_interval: 30s

sensor:
  - platform: vitoconnect
    name: "Außentemperatur"
    address: 0x01C1             # vitoconnect: address of the value
    length: 2                   # vitoconnect: length of the value
    unit_of_measurement: "°C"
    accuracy_decimals: 1
    filters:
      - multiply: 0.1
  - platform: vitoconnect
    name: "Betriebsstunden Verdichter"
    address: 0x0580
    length: 4
    unit_of_measurement: "h"
    accuracy_decimals: 1
    filters:
      # - multiply: 0.000277777777777778 # use multiply filter for ESP8266
      - lambda: return x / 3600.0;
  - platform: vitoconnect
    name: "Brennerleistung"
    address: 0xA38F
    length: 1
    unit_of_measurement: "%"
    accuracy_decimals: 1
    filters:
      - multiply: 0.5
binary_sensor:
  - platform: vitoconnect
    name: "Status Verdichter"
    address: 0x0400
```

Tested with OptoLink ESP32 adapter from here:
<https://github.com/openv/openv/wiki/Bauanleitung-ESP32-Adafruit-Feather-Huzzah32-and-Proto-Wing>

## Credits

Built based on [VitoWifi] by [Bert Melis] and inspired by [vitowifi_esphome] by [Philipp Hack].

## License

MIT License
Copyright (c) 2025 Philipp Danner

Fork additions (write support, `poll_every`, time programs, fixes) are provided under the same license.

## Support Development

### Paypal

[![](https://www.paypalobjects.com/en_US/i/btn/btn_donateCC_LG.gif)](https://www.paypal.com/cgi-bin/webscr?cmd=_s-xclick&hosted_button_id=848P2G8EA68PJ)

[ESPHome]: https://esphome.io/
[VitoWifi]: https://github.com/bertmelis/VitoWifi
[vitowifi_esphome]: https://github.com/phha/vitowifi_esphome
[Bert Melis]: https://github.com/bertmelis
[Philipp Hack]: https://github.com/phha
[GWG]: README_GWG.md