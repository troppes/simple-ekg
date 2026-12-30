#include "src/simulated_source.h"

constexpr uint32_t kSampleIntervalUs = 1000000 / ekg::kSampleRateHz;

ekg::SimulatedSource simulatedSource;
ekg::SignalSource& signalSource = simulatedSource;

uint32_t nextSampleAtUs = 0;

const char* originLabel(ekg::SignalOrigin origin) {
  return origin == ekg::SignalOrigin::Simulated ? "SIMULATED" : "SENSOR";
}

void applyHeartRate(const char* text) {
  int bpm = 0;
  if (ekg::parseHeartRate(text, bpm) && simulatedSource.setHeartRate(bpm)) {
    Serial.printf("# heart rate set to %d bpm\n", bpm);
  } else {
    Serial.printf("# invalid heart rate, enter %d to %d\n", ekg::kMinHeartRate, ekg::kMaxHeartRate);
  }
}

void readHeartRateFromSerial() {
  static char line[8];
  static size_t length = 0;

  while (Serial.available() > 0) {
    const char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line[min(length, sizeof(line) - 1)] = '\0';
      if (length >= sizeof(line)) line[0] = '\0';  // too long to be valid
      if (length > 0) applyHeartRate(line);
      length = 0;
    } else {
      if (length < sizeof(line) - 1) line[length] = c;
      if (length < sizeof(line)) ++length;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.printf("\n# simple-ekg, %d samples per second\n", ekg::kSampleRateHz);
  nextSampleAtUs = micros();
}

void loop() {
  readHeartRateFromSerial();

  if (static_cast<int32_t>(micros() - nextSampleAtUs) < 0) return;
  nextSampleAtUs += kSampleIntervalUs;

  Serial.printf("%s,%u\n", originLabel(signalSource.origin()), signalSource.nextSample());
}
