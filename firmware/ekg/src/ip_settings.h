#pragma once

#include <cstdint>
#include <string>

namespace ekg {

// Kept as text because that is how they are entered, stored and shown.
// All empty means the router assigns an address.
struct IpSettings {
  std::string address = {};
  std::string router = {};
  std::string subnet = {};

  bool automatic() const { return address.empty(); }
};

bool parseIpv4(const std::string& text, uint32_t& value);

// Returns a message for the user, or an empty string if the settings are usable.
std::string checkIpSettings(const IpSettings& settings);

}  // namespace ekg
