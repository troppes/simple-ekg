#include "usb_input.h"

#include "simulated_source.h"

namespace ekg {
namespace {

UsbInputResult event(const Event& event) { return {UsbInputResult::Type::Event, event}; }
UsbInputResult message(const std::string& text) { return {UsbInputResult::Type::Message, {}, text}; }

}  // namespace

UsbInputResult UsbInput::read(const std::string& line) {
  int heartRate = 0;
  if (parseHeartRate(line.c_str(), heartRate)) return event({EventType::SetHeartRate, heartRate});
  if (line == "samples") return event({EventType::ToggleSamples});
  if (line == "raw") return event({EventType::ToggleSensorSamples});
  if (line == "forget") return event({EventType::ForgetWifi});
  if (line == "status") return {UsbInputResult::Type::Status};
  if (line == "sources") return {UsbInputResult::Type::Sources};

  const size_t space = line.find(' ');
  const std::string name = line.substr(0, space);
  const std::string argument = space == std::string::npos ? "" : line.substr(space + 1);
  if (name == "wifi" && isValidWifiName(argument)) {
    wifiName_ = argument;
    return message("now enter: password <password>, or just password for an open network");
  }
  if (name == "password" && isValidWifiPassword(argument)) {
    if (wifiName_.empty()) return message("enter wifi <name> first");
    return event({EventType::SaveWifi, 0, {wifiName_, argument}});
  }
  return message("invalid, use: status, sources, samples, raw, wifi <name>, password <password>, forget, or a heart rate from " +
                 std::to_string(kMinHeartRate) + " to " + std::to_string(kMaxHeartRate));
}

}  // namespace ekg
