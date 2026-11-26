# Changes in this fork

Base: [dannerph/esphome_vitoconnect](https://github.com/dannerph/esphome_vitoconnect) commit `4485924` (2026-01-05).

## 2026-11-26

### Added

- `number` platform: writable 1 or 2 byte datapoints (`min_value`/`max_value` required, `step`, `multiply`).
- `switch` platform: writable on/off datapoints (`on_value`, `off_value`), default `restore_mode: DISABLED`.
- `text` platform: weekday time programs (8 bytes, 4 on/off pairs) as `05:30-08:00 16:00-22:30`, input validated in the ESP, `allow_empty` option.
- `VitoConnect::write_datapoint()`: queues a write and reads the datapoint back after the acknowledge.
- `poll_every` option for all platforms.

### Fixed

- `OptolinkDP` copy assignment: the implicit operator copied only the pointer to the write data, which was freed right after. Writes would have sent freed memory. Reads were not affected.
- Write acknowledge is no longer decoded as a value.
- `VitoConnect::_optolink` initialized with `nullptr`, `loop()` and `update()` check it.
- Priority requests are queued in FIFO order among themselves (several writes keep their order).

### Changed

- Log lines of the new platforms use the address instead of `get_name()` (deprecated in ESPHome 2026.11).

### Tested

- Vitotronic 150 KB1 (ID 2092, KW), ESPHome 2026.11.1, ESP32: party mode (0x2303) and party temperature (0x2308) written and read back, hot water time programs (0x2100 to 0x2130) written and read back.
- Time program parser: host test (encoding, round trip, 14 invalid inputs).
- Queue order: simulation (fast on/off on the same address, 7 writes in a row, ring buffer wrap, full queue).

### Known

- Remaining compiler warnings come from upstream code: `check_uart_settings()` is deprecated (removed in ESPHome 2027.3.0), function pointer casts in `Optolink::onData/onError` (unused overloads).
