#pragma once

#include <string>

#include "ip_settings.h"

namespace ekg {

struct WifiCredentials {
  std::string name = {};
  std::string password = {};  // empty for an open network
  IpSettings ip = {};
};

bool isValidWifiName(const std::string& name);
bool isValidWifiPassword(const std::string& password);

}  // namespace ekg
