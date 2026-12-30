#pragma once

#include <string>

#include "wifi_credentials.h"

namespace ekg {

enum class CommandType { Invalid, HeartRate, Status, ToggleSamples, WifiName, WifiPassword, ForgetWifi };

struct Command {
  CommandType type = CommandType::Invalid;
  int heartRate = 0;
  std::string argument = {};
};

// Parses one line typed into the serial monitor.
Command parseCommand(const std::string& line);

}  // namespace ekg
