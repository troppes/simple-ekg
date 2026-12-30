#include "sample_batch.h"

namespace ekg {
namespace {

constexpr uint8_t kMessageVersion = 1;

}  // namespace

bool SampleBatcher::add(uint16_t sample, SignalOrigin origin, int heartRate) {
  if (count_ == kSamplesPerBatch) count_ = 0;
  if (count_ == 0) batch_.firstSequence = nextSequence_;
  batch_.origin = origin;
  batch_.heartRate = heartRate > 0 && heartRate <= UINT8_MAX ? static_cast<uint8_t>(heartRate) : 0;
  batch_.samples[count_++] = sample;
  ++nextSequence_;
  return count_ == kSamplesPerBatch;
}

void encodeMessage(const SampleBatch& batch, uint8_t (&message)[kMessageBytes]) {
  message[0] = kMessageVersion;
  message[1] = batch.origin == SignalOrigin::Simulated ? 0 : 1;
  message[2] = batch.heartRate;
  message[3] = kSamplesPerBatch;
  for (size_t i = 0; i < 4; ++i) message[4 + i] = static_cast<uint8_t>(batch.firstSequence >> (8 * i));
  for (size_t i = 0; i < kSamplesPerBatch; ++i) {
    message[kMessageHeaderBytes + 2 * i] = static_cast<uint8_t>(batch.samples[i] & 0xFF);
    message[kMessageHeaderBytes + 2 * i + 1] = static_cast<uint8_t>(batch.samples[i] >> 8);
  }
}

}  // namespace ekg
