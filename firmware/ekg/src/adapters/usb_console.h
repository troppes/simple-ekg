#pragma once

#include <string>

#include "../app/controller.h"
#include "../app/network_port.h"
#include "../core/usb_input.h"
#include "ad8232.h"

namespace ekg {

class UsbConsole {
 public:
  UsbConsole(Controller& controller, const NetworkPort& network, const Ad8232& sensor)
      : controller_(controller), network_(network), sensor_(sensor) {}

  // Handles everything typed since the last call.
  void poll();
  void printStatus() const;

 private:
  void run(const std::string& line);
  void printSources() const;

  Controller& controller_;
  const NetworkPort& network_;
  const Ad8232& sensor_;
  UsbInput input_;
  std::string line_;
};

}  // namespace ekg
