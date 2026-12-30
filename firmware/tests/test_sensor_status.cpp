#include "../ekg/src/core/sensor_status.h"
#include "check.h"

int main() {
  using ekg::ElectrodePin;
  using ekg::SensorStatus;
  const ElectrodePin nothing = {false, true}, low = {false, false}, high = {true, true};

  check(ekg::sensorStatus(nothing, nothing) == SensorStatus::NotConnected, "pins that follow the pull have no sensor");
  check(ekg::sensorStatus(low, nothing) == SensorStatus::NotConnected, "one missing wire counts as not connected");
  check(ekg::sensorStatus(nothing, high) == SensorStatus::NotConnected, "a missing wire is not reported as a loose electrode");
  check(ekg::sensorStatus(low, low) == SensorStatus::ElectrodesAttached, "both low means attached");
  check(ekg::sensorStatus(high, low) == SensorStatus::ElectrodesLoose, "LO+ high means loose");
  check(ekg::sensorStatus(low, high) == SensorStatus::ElectrodesLoose, "LO- high means loose");
  return finish();
}
