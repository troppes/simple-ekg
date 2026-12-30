#pragma once

namespace ekg {

enum class SensorStatus { NotConnected, ElectrodesLoose, ElectrodesAttached };

// An electrode pin of the AD8232, read once while pulled low and once while pulled high.
// The sensor drives the pin itself, so a pin that follows the pull has nothing connected to it.
struct ElectrodePin {
  bool whenPulledLow = false;
  bool whenPulledHigh = false;
};

SensorStatus sensorStatus(const ElectrodePin& plus, const ElectrodePin& minus);

}  // namespace ekg
