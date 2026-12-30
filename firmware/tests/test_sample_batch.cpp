#include "../ekg/src/core/sample_batch.h"
#include "check.h"

namespace {

using ekg::kSamplesPerBatch;
using ekg::SignalOrigin;

void testBatches() {
  ekg::SampleBatcher batcher;
  uint32_t expectedSequence = 0;
  bool correct = true;
  int batches = 0;
  for (int i = 0; i < 95; ++i) {
    if (!batcher.add(static_cast<uint16_t>(i), SignalOrigin::Sensor, 72)) continue;
    ++batches;
    correct = correct && batcher.batch().firstSequence == expectedSequence;
    for (size_t s = 0; s < kSamplesPerBatch; ++s) correct = correct && batcher.batch().samples[s] == expectedSequence + s;
    expectedSequence += kSamplesPerBatch;
  }
  check(batches == 9, "a batch is complete after every 10 samples");
  check(correct, "no sample is lost, repeated or numbered wrongly");
}

void testHeartRate() {
  const auto heartRateFor = [](int heartRate) {
    ekg::SampleBatcher batcher;
    batcher.add(0, SignalOrigin::Sensor, heartRate);
    return batcher.batch().heartRate;
  };
  check(heartRateFor(220) == 220, "passes on the heart rate");
  check(heartRateFor(0) == 0 && heartRateFor(-1) == 0 && heartRateFor(300) == 0, "sends 0 if the heart rate is not usable");
}

void testMessage() {
  ekg::SampleBatch batch;
  batch.firstSequence = 0x01020304;
  batch.origin = SignalOrigin::Sensor;
  batch.heartRate = 72;
  batch.samples[0] = 0x0ABC;
  batch.samples[9] = 0x0FFF;
  uint8_t message[ekg::kMessageBytes];
  ekg::encodeMessage(batch, message);
  check(message[0] == 1 && message[1] == 1 && message[2] == 72 && message[3] == 10, "header has version, source, heart rate and count");
  check(message[4] == 4 && message[5] == 3 && message[6] == 2 && message[7] == 1, "sequence number is little-endian");
  check(message[8] == 0xBC && message[9] == 0x0A && message[26] == 0xFF && message[27] == 0x0F, "samples are little-endian");
  batch.origin = SignalOrigin::Simulated;
  ekg::encodeMessage(batch, message);
  check(message[1] == 0, "marks a simulated signal");
}

}  // namespace

int main() {
  testBatches();
  testHeartRate();
  testMessage();
  return finish();
}
