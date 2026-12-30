#pragma once

#include <string>
#include <vector>

#include "../core/wifi_credentials.h"

namespace ekg {

enum class NetworkMode { Offline, Wifi, Hotspot };

struct NetworkStatus {
  NetworkMode mode = NetworkMode::Offline;
  std::string name = {};
  std::string address = {};
  std::string problem = {};  // why the saved Wi-Fi could not be used, for the user
};

struct NearbyWifi {
  std::string name = {};
  int signal = 0;  // dBm, closer to 0 is stronger
  bool secured = true;
};

class NetworkPort {
 public:
  virtual ~NetworkPort() = default;

  virtual NetworkStatus status() const = 0;
  virtual WifiCredentials savedWifi() const = 0;
  virtual std::vector<NearbyWifi> nearbyWifis() = 0;  // blocks for several seconds

  // Only called by the controller. Both take effect after a restart and return false if storing failed.
  virtual bool saveWifi(const WifiCredentials& credentials) = 0;
  virtual bool forgetWifi() = 0;
};

}  // namespace ekg
