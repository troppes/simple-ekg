#include "sensor_status.h"

namespace ekg {
namespace {

bool isDriven(const ElectrodePin& pin) { return pin.whenPulledLow == pin.whenPulledHigh; }

}  // namespace

SensorStatus sensorStatus(const ElectrodePin& plus, const ElectrodePin& minus) {
  if (!isDriven(plus) || !isDriven(minus)) return SensorStatus::NotConnected;
  // The AD8232 sets the pin high when the electrode is off.
  const bool loose = plus.whenPulledLow || minus.whenPulledLow;
  return loose ? SensorStatus::ElectrodesLoose : SensorStatus::ElectrodesAttached;
}

}  // namespace ekg
