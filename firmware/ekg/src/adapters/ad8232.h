#pragma once

#include <cstdint>

#include "../core/sensor_status.h"

namespace ekg {

// The analog heart sensor. The wiring is described in docs/ad8232.md.
class Ad8232 {
 public:
  void start();
  uint16_t readRaw() const;  // 0 to kMaxRaw
  SensorStatus status() const;
};

}  // namespace ekg
