#pragma once

#include <string>

#include "../app/controller.h"
#include "../app/network_port.h"
#include "../core/usb_input.h"

namespace ekg {

class UsbConsole {
 public:
  UsbConsole(Controller& controller, const NetworkPort& network) : controller_(controller), network_(network) {}

  // Handles everything typed since the last call.
  void poll();
  void printStatus() const;

 private:
  void run(const std::string& line);

  Controller& controller_;
  const NetworkPort& network_;
  UsbInput input_;
  std::string line_;
};

}  // namespace ekg
