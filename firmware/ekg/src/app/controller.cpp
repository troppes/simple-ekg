#include "controller.h"

namespace ekg {
namespace {

constexpr uint32_t kRestartDelayMs = 1500;

}  // namespace

Controller::Result Controller::handle(const Event& event) {
  const std::lock_guard<std::mutex> lock(mutex_);
  switch (event.type) {
    case EventType::SetHeartRate:
      if (!simulatedSource_.setHeartRate(event.heartRate)) return {false, "This heart rate is not supported."};
      return {true, "Heart rate set to " + std::to_string(event.heartRate) + " bpm."};
    case EventType::ToggleSamples:
      samplesVisible_ = !samplesVisible_;
      return {};
    case EventType::ToggleSensorSamples:
      sensorSamplesVisible_ = !sensorSamplesVisible_;
      return {};
    case EventType::SaveWifi:
      return restartAfter(network_.saveWifi(event.wifi), "Could not save. Please try again.");
    case EventType::ForgetWifi:
      return restartAfter(network_.forgetWifi(), "Could not delete. Please try again.");
  }
  return {false, "Unknown event."};
}

bool Controller::restartDue() const {
  return restartRequested_ && clock_() - restartRequestedAtMs_ >= kRestartDelayMs;
}

Controller::Result Controller::restartAfter(bool stored, const char* error) {
  if (!stored) return {false, error};
  restartRequestedAtMs_ = clock_();
  restartRequested_ = true;
  return {true, "Stored, restarting."};
}

}  // namespace ekg
