#pragma once
#include <array>
#include <cmath>
#include <cstdlib>
#include <string_view>

namespace esphome::homelab_ampel::model {
enum class Level { OK, UNKNOWN, WARNING, CRITICAL };
enum class State { ONLINE, OFFLINE, NO_DATA, LINE, BATTERY, LOW };
struct Status {
  Level level;
  State state;
};

inline double value(const char *raw) {
  char *end = nullptr;
  const double n = std::strtod(raw, &end);
  return end != raw && *end == '\0' && std::isfinite(n) && n >= 0 ? n : -1;
}

inline bool recent(unsigned now, double stamp) {
  return now > 0 && stamp > 0 && stamp <= now + 5.0 && now - stamp <= 180.0;
}

inline Status service(std::string_view raw, bool critical, bool fresh = true) {
  if (!fresh) return {Level::UNKNOWN, State::NO_DATA};
  if (raw == "on" || raw == "up") return {Level::OK, State::ONLINE};
  if (raw == "off" || raw == "down") return {critical ? Level::CRITICAL : Level::WARNING, State::OFFLINE};
  return {Level::UNKNOWN, State::NO_DATA};
}

inline bool token(std::string_view raw, std::string_view wanted) {
  for (size_t start = 0; start < raw.size();) {
    const size_t end = raw.find_first_of(" \t\r\n", start);
    if (raw.substr(start, end == raw.npos ? raw.npos : end - start) == wanted) return true;
    if (end == raw.npos) break;
    start = end + 1;
  }
  return false;
}

inline double seconds(double raw, std::string_view unit) {
  if (raw < 0) return -1;
  if (unit == "s" || unit.empty()) return raw;
  if (unit == "min") return raw * 60;
  if (unit == "h") return raw * 3600;
  return -1;
}

inline Status ups(std::string_view raw, double remaining) {
  if (token(raw, "LB")) return {Level::CRITICAL, State::LOW};
  if (token(raw, "OB")) {
    if (remaining >= 0 && remaining < 300) return {Level::CRITICAL, State::LOW};
    return {Level::WARNING, State::BATTERY};
  }
  if (token(raw, "OL")) return {Level::OK, State::LINE};
  return {Level::UNKNOWN, State::NO_DATA};
}

// Stable severity ordering, without heap allocation: equal states keep their configured order.
template <size_t N> void rank(std::array<Status, N> &states, std::array<size_t, N> &indices, size_t count) {
  for (size_t i = 1; i < count; ++i) {
    const size_t index = indices[i];
    size_t j = i;
    while (j > 0 && states[index].level > states[indices[j - 1]].level) {
      indices[j] = indices[j - 1];
      --j;
    }
    indices[j] = index;
  }
}
}  // namespace esphome::homelab_ampel::model
