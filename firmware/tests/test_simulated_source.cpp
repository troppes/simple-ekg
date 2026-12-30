#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "../ekg/src/simulated_source.h"

namespace {

int failures = 0;

void check(bool condition, const char* description) {
  std::printf("%s  %s\n", condition ? "ok  " : "FAIL", description);
  if (!condition) ++failures;
}

std::vector<int> collect(ekg::SignalSource& source, int seconds) {
  std::vector<int> samples;
  for (int i = 0; i < seconds * ekg::kSampleRateHz; ++i) samples.push_back(source.nextSample());
  return samples;
}

int countBeats(const std::vector<int>& samples) {
  constexpr int kThreshold = 2900;
  int beats = 0;
  for (size_t i = 1; i < samples.size(); ++i) {
    if (samples[i - 1] < kThreshold && samples[i] >= kThreshold) ++beats;
  }
  return beats;
}

void testBeatCountMatchesHeartRate() {
  for (int bpm : {30, 40, 60, 90, 120, 180, 220}) {
    ekg::SimulatedSource source;
    source.setHeartRate(bpm);
    const int beats = countBeats(collect(source, 60));
    char description[64];
    std::snprintf(description, sizeof(description), "%d bpm gives %d beats in 60 s", bpm, beats);
    check(std::abs(beats - bpm) <= 1, description);
  }
}

void testShapeStaysWithinAdcRange() {
  for (int bpm : {30, 60, 220}) {
    ekg::SimulatedSource source;
    source.setHeartRate(bpm);
    const auto samples = collect(source, 10);
    const auto range = std::minmax_element(samples.begin(), samples.end());
    check(*range.first > 0 && *range.second < ekg::kMaxRaw, "signal does not clip");
    check(*range.second > 3000 && *range.first < 2000, "R peak goes up and Q/S waves go down");
  }
}

void testHeartRateChange() {
  ekg::SimulatedSource source;
  check(source.heartRate() == ekg::kDefaultHeartRate, "starts at the default heart rate");
  collect(source, 10);
  check(source.setHeartRate(120), "accepts a new heart rate while running");
  check(std::abs(countBeats(collect(source, 60)) - 120) <= 1, "new heart rate takes effect");
  check(!source.setHeartRate(ekg::kMinHeartRate - 1), "rejects a heart rate that is too low");
  check(!source.setHeartRate(ekg::kMaxHeartRate + 1), "rejects a heart rate that is too high");
  check(source.heartRate() == 120, "keeps the old heart rate after a rejected change");
}

void testParseHeartRate() {
  int bpm = 0;
  check(ekg::parseHeartRate("90", bpm) && bpm == 90, "parses a valid heart rate");
  for (const char* text : {"", "abc", "90x", "-60", "0", "29", "221", "99999999999999999999"}) {
    bpm = 75;
    char description[64];
    std::snprintf(description, sizeof(description), "rejects \"%s\"", text);
    check(!ekg::parseHeartRate(text, bpm) && bpm == 75, description);
  }
}

void testOrigin() {
  ekg::SimulatedSource source;
  check(source.origin() == ekg::SignalOrigin::Simulated, "is marked as simulated");
}

}  // namespace

int main() {
  testBeatCountMatchesHeartRate();
  testShapeStaysWithinAdcRange();
  testHeartRateChange();
  testParseHeartRate();
  testOrigin();
  std::printf("\n%d failed\n", failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
