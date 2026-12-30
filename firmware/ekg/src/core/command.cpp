#include "command.h"

#include "simulated_source.h"

namespace ekg {

Command parseCommand(const std::string& line) {
  int heartRate = 0;
  if (parseHeartRate(line.c_str(), heartRate)) return {CommandType::HeartRate, heartRate};
  if (line == "status") return {CommandType::Status};
  if (line == "samples") return {CommandType::ToggleSamples};
  if (line == "forget") return {CommandType::ForgetWifi};

  const size_t space = line.find(' ');
  const std::string name = line.substr(0, space);
  const std::string argument = space == std::string::npos ? "" : line.substr(space + 1);
  if (name == "wifi" && isValidWifiName(argument)) return {CommandType::WifiName, 0, argument};
  if (name == "password" && isValidWifiPassword(argument)) return {CommandType::WifiPassword, 0, argument};
  return {};
}

}  // namespace ekg
