#pragma once

#include <cstdint>

namespace ekg {

constexpr int kSampleRateHz = 250;
constexpr uint16_t kMaxRaw = 4095;

enum class SignalOrigin { Simulated, Sensor };

class SignalSource {
 public:
  virtual ~SignalSource() = default;

  // Returns the next sample in 12-bit ADC counts (0 to kMaxRaw).
  virtual uint16_t nextSample() = 0;
  virtual SignalOrigin origin() const = 0;
};

}  // namespace ekg
