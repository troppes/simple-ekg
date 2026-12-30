#pragma once

#include <string>

#include "wifi_credentials.h"

namespace ekg {

struct WifiForm {
  WifiCredentials credentials = {};
  std::string error = {};  // a message for the user, empty if the form is valid
};

// Reads a URL-encoded form. An empty password keeps the saved one if the name is unchanged.
WifiForm parseWifiForm(const std::string& body, const WifiCredentials& saved);

std::string jsonString(const std::string& text);

}  // namespace ekg
