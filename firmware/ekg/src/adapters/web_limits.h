#pragma once

#include <cstddef>

namespace ekg {

// Several phones, each with a few connections. The ESP32 allows 13 for the web server.
constexpr size_t kMaxConnections = 10;

}  // namespace ekg
