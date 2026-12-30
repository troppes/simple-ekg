#include "simulated_source.h"

#include <cmath>
#include <cstdlib>

namespace ekg {
namespace {

// Matches the AD8232: half the 3.3 V supply as baseline and a gain of about 1100.
constexpr float kBaselineRaw = 2048.0f;
constexpr float kRawPerMillivolt = 1365.0f;

struct Wave {
  float millivolts;
  float centerSeconds;  // relative to the R peak
  float widthSeconds;
  bool scalesWithRate;  // P and T move closer to the R peak as the heart beats faster
};

constexpr Wave kWaves[] = {
    {0.12f, -0.16f, 0.022f, true},    // P
    {-0.12f, -0.028f, 0.008f, false}, // Q
    {1.0f, 0.0f, 0.010f, false},      // R
    {-0.22f, 0.030f, 0.010f, false},  // S
    {0.28f, 0.27f, 0.045f, true},     // T
};

float millivoltsAt(float seconds, float rateScale) {
  float sum = 0.0f;
  for (const Wave& wave : kWaves) {
    const float scale = wave.scalesWithRate ? rateScale : 1.0f;
    const float distance = (seconds - wave.centerSeconds * scale) / (wave.widthSeconds * scale);
    sum += wave.millivolts * std::exp(-0.5f * distance * distance);
  }
  return sum;
}

}  // namespace

bool parseHeartRate(const char* text, int& bpm) {
  char* end = nullptr;
  const long value = std::strtol(text, &end, 10);
  if (end == text || *end != '\0' || value < kMinHeartRate || value > kMaxHeartRate) return false;
  bpm = static_cast<int>(value);
  return true;
}

bool SimulatedSource::setHeartRate(int bpm) {
  if (bpm < kMinHeartRate || bpm > kMaxHeartRate) return false;
  heartRate_ = bpm;
  return true;
}

uint16_t SimulatedSource::nextSample() {
  const float beatSeconds = 60.0f / heartRate_;
  const float rateScale = std::sqrt(beatSeconds);

  // Include the neighboring beats so waves that cross a beat boundary stay smooth.
  float millivolts = 0.0f;
  for (int beat = -1; beat <= 1; ++beat) {
    millivolts += millivoltsAt((beatPosition_ + beat) * beatSeconds, rateScale);
  }

  beatPosition_ += 1.0f / (beatSeconds * kSampleRateHz);
  if (beatPosition_ >= 1.0f) beatPosition_ -= 1.0f;

  return static_cast<uint16_t>(std::lround(kBaselineRaw + millivolts * kRawPerMillivolt));
}

}  // namespace ekg
