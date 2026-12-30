#pragma once

#include "../app/network_port.h"

namespace ekg {

class WifiNetwork : public NetworkPort {
 public:
  // Joins the saved Wi-Fi or opens the hotspot. Searching takes up to about 3 seconds;
  // if the Wi-Fi is found, connecting may take up to 20 more.
  // The mode then stays the same until the next restart, so it can't change during a recording.
  void start();

  NetworkStatus status() const override;
  WifiCredentials savedWifi() const override;
  std::vector<NearbyWifi> nearbyWifis() override;
  bool saveWifi(const WifiCredentials& credentials) override;
  bool forgetWifi() override;

 private:
  NetworkMode mode_ = NetworkMode::Offline;
  std::string problem_;
};

}  // namespace ekg
