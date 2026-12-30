#pragma once

#include <string>

namespace ekg {

struct WifiCredentials {
  std::string name;
  std::string password;  // empty for an open network
};

bool isValidWifiName(const std::string& name);
bool isValidWifiPassword(const std::string& password);

}  // namespace ekg
