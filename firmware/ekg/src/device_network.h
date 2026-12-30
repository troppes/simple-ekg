#pragma once

#include <string>

#include "wifi_credentials.h"

namespace ekg {

enum class NetworkMode { Offline, Wifi, Hotspot };

struct NetworkStatus {
  NetworkMode mode = NetworkMode::Offline;
  std::string name = {};
  std::string address = {};
};

// Joins the saved Wi-Fi or opens the hotspot. Searching takes up to about 3 seconds;
// if the Wi-Fi is found, connecting may take up to 20 more.
// The mode then stays the same until the next restart, so it can't change during a recording.
void startNetwork();

NetworkStatus networkStatus();

// Both take effect after a restart and return false if storing failed.
bool saveWifi(const WifiCredentials& credentials);
bool forgetWifi();

}  // namespace ekg
