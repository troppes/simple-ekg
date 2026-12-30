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

// Joins the saved Wi-Fi or opens the hotspot. Searching takes up to about 3 seconds;
// if the Wi-Fi is found, connecting may take up to 20 more.
// The mode then stays the same until the next restart, so it can't change during a recording.
void startNetwork();

NetworkStatus networkStatus();

// Blocks for about 2 seconds.
std::vector<NearbyWifi> nearbyWifis();

WifiCredentials savedWifi();

// Both take effect after a restart and return false if storing failed.
bool saveWifi(const WifiCredentials& credentials);
bool forgetWifi();

// Leaves time to answer the browser first. restartIfScheduled() must be called regularly.
void scheduleRestart();
void restartIfScheduled();

}  // namespace ekg
