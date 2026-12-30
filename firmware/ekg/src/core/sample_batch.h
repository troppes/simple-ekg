#pragma once

#include <cstddef>
#include <cstdint>

#include "signal_source.h"

namespace ekg {

constexpr size_t kSamplesPerBatch = 10;  // 40 ms

struct SampleBatch {
  uint32_t firstSequence = 0;
  SignalOrigin origin = SignalOrigin::Simulated;
  uint8_t heartRate = 0;  // 0 if not available
  uint16_t samples[kSamplesPerBatch] = {};
};

// Numbers the samples and groups them into batches.
class SampleBatcher {
 public:
  // Returns true when the batch is complete; it then stays valid until the next call.
  bool add(uint16_t sample, SignalOrigin origin, int heartRate);
  const SampleBatch& batch() const { return batch_; }

 private:
  SampleBatch batch_;
  size_t count_ = 0;
  uint32_t nextSequence_ = 0;
};

// The message sent to the browser, described in docs/live-stream.md.
constexpr size_t kMessageHeaderBytes = 8;
constexpr size_t kMessageBytes = kMessageHeaderBytes + 2 * kSamplesPerBatch;

void encodeMessage(const SampleBatch& batch, uint8_t (&message)[kMessageBytes]);

}  // namespace ekg
