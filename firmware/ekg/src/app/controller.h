#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

#include "../core/event.h"
#include "../core/simulated_source.h"
#include "network_port.h"

namespace ekg {

// The only place that changes state. The web page and USB run in different tasks,
// so events are handled one at a time. Sampling must never call handle(), since it can wait.
class Controller {
 public:
  using Clock = uint32_t (*)();  // milliseconds, may overflow

  struct Result {
    bool ok = true;
    std::string message = {};  // for the user
  };

  Controller(SimulatedSource& simulatedSource, NetworkPort& network, Clock clock)
      : simulatedSource_(simulatedSource), network_(network), clock_(clock) {}

  Result handle(const Event& event);

  bool samplesVisible() const { return samplesVisible_; }
  bool sensorSamplesVisible() const { return sensorSamplesVisible_; }

  // Becomes true a moment after a change that needs a restart, so the browser still gets its answer.
  bool restartDue() const;

 private:
  Result restartAfter(bool stored, const char* error);

  SimulatedSource& simulatedSource_;
  NetworkPort& network_;
  const Clock clock_;
  std::mutex mutex_;
  std::atomic<bool> samplesVisible_{false};
  std::atomic<bool> sensorSamplesVisible_{false};
  std::atomic<bool> restartRequested_{false};
  std::atomic<uint32_t> restartRequestedAtMs_{0};
};

}  // namespace ekg
