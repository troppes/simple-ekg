#include "ad8232.h"

#include <Arduino.h>

namespace ekg {
namespace {

constexpr uint8_t kOutputPin = 34;  // on ADC1, because ADC2 doesn't work together with Wi-Fi
constexpr uint8_t kLeadOffPlusPin = 32;
constexpr uint8_t kLeadOffMinusPin = 33;
constexpr uint8_t kAdcBits = 12;
constexpr uint32_t kPullSettleUs = 20;

bool readWithPull(uint8_t pin, uint8_t mode) {
  pinMode(pin, mode);
  delayMicroseconds(kPullSettleUs);
  return digitalRead(pin) == HIGH;
}

ElectrodePin readElectrode(uint8_t pin) {
  const bool whenPulledHigh = readWithPull(pin, INPUT_PULLUP);
  const bool whenPulledLow = readWithPull(pin, INPUT_PULLDOWN);
  return {whenPulledLow, whenPulledHigh};
}

}  // namespace

void Ad8232::start() {
  analogReadResolution(kAdcBits);
  pinMode(kLeadOffPlusPin, INPUT_PULLDOWN);
  pinMode(kLeadOffMinusPin, INPUT_PULLDOWN);
}

uint16_t Ad8232::readRaw() const { return analogRead(kOutputPin); }

SensorStatus Ad8232::status() const { return sensorStatus(readElectrode(kLeadOffPlusPin), readElectrode(kLeadOffMinusPin)); }

}  // namespace ekg
