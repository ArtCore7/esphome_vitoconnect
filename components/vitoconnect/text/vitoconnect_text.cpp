#include "vitoconnect_text.h"
#include "esphome/core/log.h"

#include <cctype>
#include <cstdio>

namespace esphome {
namespace vitoconnect {

static const char *const TAG = "vitoconnect.text";

static const uint8_t UNUSED = 0xFF;

// ---------- encoding helpers ----------

static bool decode_time(uint8_t b, char *out /* "HH:MM" + \0 */) {
  const uint8_t hour = b >> 3;
  const uint8_t minute = (b & 0x07) * 10;
  if (hour > 24 || minute > 50 || (hour == 24 && minute != 0)) {
    snprintf(out, 6, "??:??");
    return false;
  }
  snprintf(out, 6, "%02u:%02u", hour, minute);
  return true;
}

std::string OPTOLINKTimer::format_timer(const uint8_t *data) {
  std::string result;
  for (uint8_t i = 0; i < TIMER_BYTES; i += 2) {
    const uint8_t on = data[i];
    const uint8_t off = data[i + 1];
    if (on == UNUSED && off == UNUSED) continue;
    char a[6], b[6];
    if (on == UNUSED) {
      snprintf(a, sizeof(a), "--:--");
    } else {
      decode_time(on, a);
    }
    if (off == UNUSED) {
      snprintf(b, sizeof(b), "--:--");
    } else {
      decode_time(off, b);
    }
    if (!result.empty()) result += ' ';
    result += a;
    result += '-';
    result += b;
  }
  return result.empty() ? std::string("aus") : result;
}

// Parses "HH:MM" at position pos, advances pos. Returns minutes since 00:00 or -1.
static int parse_hhmm(const std::string &s, size_t &pos) {
  int hour = 0, minute = 0, digits = 0;
  while (pos < s.size() && isdigit((unsigned char) s[pos]) && digits < 2) {
    hour = hour * 10 + (s[pos] - '0');
    ++pos;
    ++digits;
  }
  if (digits == 0 || pos >= s.size() || s[pos] != ':') return -1;
  ++pos;
  digits = 0;
  while (pos < s.size() && isdigit((unsigned char) s[pos]) && digits < 2) {
    minute = minute * 10 + (s[pos] - '0');
    ++pos;
    ++digits;
  }
  if (digits != 2) return -1;
  if (hour > 24 || minute > 59) return -1;
  if (hour == 24 && minute != 0) return -1;
  return hour * 60 + minute;
}

bool OPTOLINKTimer::parse_timer(const std::string &value, uint8_t *out, std::string &error) {
  for (uint8_t i = 0; i < TIMER_BYTES; ++i) out[i] = UNUSED;

  // Normalize: trim, lower case for keywords.
  std::string s;
  for (char c : value) s += (char) tolower((unsigned char) c);
  size_t start = s.find_first_not_of(" \t");
  if (start == std::string::npos) {
    error = "leere Eingabe";
    return false;
  }
  s = s.substr(start);
  s.erase(s.find_last_not_of(" \t") + 1);
  if (s == "aus" || s == "-" || s == "off") return true;  // all slots unused

  size_t pos = 0;
  uint8_t pairs = 0;
  int last_end = -1;
  while (pos < s.size()) {
    // skip separators
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == ',' || s[pos] == ';' || s[pos] == '\t')) ++pos;
    if (pos >= s.size()) break;
    if (pairs >= 4) {
      error = "mehr als 4 Zeiträume";
      return false;
    }
    const int on = parse_hhmm(s, pos);
    if (on < 0 || pos >= s.size() || s[pos] != '-') {
      error = "Format HH:MM-HH:MM erwartet";
      return false;
    }
    ++pos;
    const int off = parse_hhmm(s, pos);
    if (off < 0) {
      error = "Format HH:MM-HH:MM erwartet";
      return false;
    }
    if (on % 10 != 0 || off % 10 != 0) {
      error = "nur 10-Minuten-Raster erlaubt";
      return false;
    }
    if (on >= 24 * 60) {
      error = "Beginn 24:00 nicht erlaubt";
      return false;
    }
    if (off <= on) {
      error = "Ende muss nach Beginn liegen";
      return false;
    }
    if (on < last_end) {
      error = "Zeiträume müssen aufsteigend und überschneidungsfrei sein";
      return false;
    }
    out[pairs * 2] = (uint8_t) ((on / 60) * 8 + (on % 60) / 10);
    out[pairs * 2 + 1] = (uint8_t) ((off / 60) * 8 + (off % 60) / 10);
    last_end = off;
    ++pairs;
  }
  if (pairs == 0) {
    error = "kein Zeitraum erkannt";
    return false;
  }
  return true;
}

// ---------- entity ----------

void OPTOLINKTimer::decode(uint8_t *data, uint8_t length, Datapoint *dp) {
  if (length < TIMER_BYTES || this->_length != TIMER_BYTES) {
    ESP_LOGW(TAG, "%04X: received %d bytes, expected %d", this->_address, length, TIMER_BYTES);
    return;
  }
  ESP_LOGD(TAG, "%04X: raw %02X %02X %02X %02X %02X %02X %02X %02X", this->_address, data[0], data[1], data[2],
           data[3], data[4], data[5], data[6], data[7]);
  this->publish_state(format_timer(data));
}

void OPTOLINKTimer::control(const std::string &value) {
  if (this->parent_ == nullptr) {
    ESP_LOGE(TAG, "%04X: no parent set", this->_address);
    return;
  }
  uint8_t raw[TIMER_BYTES];
  std::string error;
  if (!parse_timer(value, raw, error)) {
    ESP_LOGW(TAG, "%04X: Eingabe '%s' abgelehnt: %s", this->_address, value.c_str(), error.c_str());
    // Show the controller value again instead of the rejected input.
    const std::string current = this->state;  // copy, avoid aliasing own buffer
    this->publish_state(current);
    return;
  }
  bool empty = true;
  for (uint8_t i = 0; i < TIMER_BYTES; ++i) {
    if (raw[i] != UNUSED) empty = false;
  }
  if (empty && !this->allow_empty_) {
    ESP_LOGW(TAG, "%04X: 'aus' ist für dieses Zeitprogramm gesperrt (allow_empty: false)", this->_address);
    const std::string current = this->state;  // copy, avoid aliasing own buffer
    this->publish_state(current);
    return;
  }
  ESP_LOGI(TAG, "%04X: writing '%s' -> %02X %02X %02X %02X %02X %02X %02X %02X", this->_address, value.c_str(),
           raw[0], raw[1], raw[2], raw[3], raw[4], raw[5], raw[6], raw[7]);
  // No optimistic publish: the entity updates after the controller has been read back.
  this->parent_->write_datapoint(this, raw, TIMER_BYTES);
}

}  // namespace vitoconnect
}  // namespace esphome
