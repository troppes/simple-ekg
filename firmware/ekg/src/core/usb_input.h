#pragma once

#include <string>

#include "event.h"

namespace ekg {

struct UsbInputResult {
  enum class Type { Event, Status, Sources, Message };

  Type type = Type::Message;
  Event event = {};
  std::string message = {};
};

// Turns typed lines into events. Remembers the Wi-Fi name until its password is entered.
class UsbInput {
 public:
  UsbInputResult read(const std::string& line);

 private:
  std::string wifiName_;
};

}  // namespace ekg
