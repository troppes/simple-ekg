#pragma once

#include "wifi_credentials.h"

namespace ekg {

enum class EventType { SetHeartRate, ToggleSamples, ToggleSensorSamples, SaveWifi, ForgetWifi };

// Something the user wants to change, no matter whether it comes from the web page or USB.
struct Event {
  EventType type = EventType::ToggleSamples;
  int heartRate = 0;
  WifiCredentials wifi = {};
};

}  // namespace ekg
