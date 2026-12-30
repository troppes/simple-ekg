#pragma once

#include <atomic>

#include "signal_source.h"

namespace ekg {

constexpr int kMinHeartRate = 30;
constexpr int kMaxHeartRate = 220;
constexpr int kDefaultHeartRate = 60;

// Reads a whole number within the supported range. Leaves bpm unchanged on failure.
bool parseHeartRate(const char* text, int& bpm);

class SimulatedSource : public SignalSource {
 public:
  uint16_t nextSample() override;
  SignalOrigin origin() const override { return SignalOrigin::Simulated; }

  // Returns false and keeps the current rate if bpm is out of range.
  bool setHeartRate(int bpm);
  int heartRate() const { return heartRate_; }

 private:
  std::atomic<int> heartRate_{kDefaultHeartRate};  // can be changed by another task
  float beatPosition_ = 0.5f;  // 0 to 1 within a beat; the R peak is at 0
};

}  // namespace ekg
