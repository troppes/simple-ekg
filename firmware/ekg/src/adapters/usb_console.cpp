#include "usb_console.h"

#include <Arduino.h>

namespace ekg {
namespace {

constexpr size_t kMaxLineLength = 80;

const char* describe(SensorStatus status) {
  switch (status) {
    case SensorStatus::NotConnected:
      return "not connected";
    case SensorStatus::ElectrodesLoose:
      return "connected, electrodes loose";
    case SensorStatus::ElectrodesAttached:
      return "connected, electrodes attached";
  }
  return "unknown";
}

}  // namespace

void UsbConsole::poll() {
  while (Serial.available() > 0) {
    const char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line_.size() <= kMaxLineLength) line_ += c;
      continue;
    }
    // A line that is too long was cut off, so it must not be run.
    if (!line_.empty()) run(line_.size() > kMaxLineLength ? "" : line_);
    line_.clear();
  }
}

void UsbConsole::run(const std::string& line) {
  const UsbInputResult result = input_.read(line);
  switch (result.type) {
    case UsbInputResult::Type::Status:
      printStatus();
      break;
    case UsbInputResult::Type::Sources:
      printSources();
      break;
    case UsbInputResult::Type::Message:
      Serial.printf("# %s\n", result.message.c_str());
      break;
    case UsbInputResult::Type::Event: {
      const Controller::Result handled = controller_.handle(result.event);
      if (!handled.message.empty()) Serial.printf("# %s\n", handled.message.c_str());
      break;
    }
  }
}

void UsbConsole::printSources() const {
  Serial.println("# test data: in use");
  Serial.printf("# AD8232: %s\n", describe(sensor_.status()));
  Serial.println("# ADS1293: not supported yet");
}

void UsbConsole::printStatus() const {
  const NetworkStatus status = network_.status();
  switch (status.mode) {
    case NetworkMode::Wifi:
      Serial.printf("# mode: Wi-Fi \"%s\"\n", status.name.c_str());
      break;
    case NetworkMode::Hotspot:
      Serial.printf("# mode: hotspot \"%s\", no password\n", status.name.c_str());
      break;
    case NetworkMode::Offline:
      Serial.println("# mode: offline, could not open the hotspot");
      return;
  }
  Serial.printf("# open http://ekg.local or http://%s\n", status.address.c_str());
}

}  // namespace ekg
