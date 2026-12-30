#include <atomic>
#include <chrono>
#include <thread>

#include "../ekg/src/app/controller.h"
#include "check.h"

namespace {

using ekg::Controller;
using ekg::EventType;

uint32_t now = 0;
uint32_t testClock() { return now; }

class FakeNetwork : public ekg::NetworkPort {
 public:
  ekg::NetworkStatus status() const override { return {}; }
  ekg::WifiCredentials savedWifi() const override { return saved; }
  std::vector<ekg::NearbyWifi> nearbyWifis() override { return {}; }
  bool saveWifi(const ekg::WifiCredentials& credentials) override {
    if (works) saved = credentials;
    return works;
  }
  bool forgetWifi() override { return saveWifi({}); }

  bool works = true;
  ekg::WifiCredentials saved = {};
};

struct Setup {
  ekg::SimulatedSource source;
  FakeNetwork network;
  Controller controller{source, network, testClock};
};

void testHeartRate() {
  Setup setup;
  check(setup.controller.handle({EventType::SetHeartRate, 120}).ok && setup.source.heartRate() == 120, "sets the heart rate");
  const auto result = setup.controller.handle({EventType::SetHeartRate, 999});
  check(!result.ok && !result.message.empty() && setup.source.heartRate() == 120, "rejects an unsupported heart rate");
  check(!setup.controller.restartDue(), "does not restart for a heart rate");
}

void testSamples() {
  Setup setup;
  check(!setup.controller.samplesVisible(), "samples are hidden at first");
  setup.controller.handle({EventType::ToggleSamples});
  check(setup.controller.samplesVisible(), "samples can be shown");
  setup.controller.handle({EventType::ToggleSamples});
  check(!setup.controller.samplesVisible(), "samples can be hidden again");
  setup.controller.handle({EventType::ToggleSensorSamples});
  check(setup.controller.sensorSamplesVisible() && !setup.controller.samplesVisible(), "sensor samples are shown on their own");
}

void testWifi() {
  now = 0xFFFFFF00;  // the clock overflows during the delay
  Setup setup;
  check(setup.controller.handle({EventType::SaveWifi, 0, {"Home", "12345678"}}).ok, "saves the Wi-Fi");
  check(setup.network.saved.name == "Home" && setup.network.saved.password == "12345678", "passes on the details");
  check(!setup.controller.restartDue(), "leaves time to answer the browser");
  now += 1499;
  check(!setup.controller.restartDue(), "does not restart too early");
  now += 1;
  check(setup.controller.restartDue(), "then restarts");

  Setup other;
  other.network.saved = {"Home", "12345678"};
  check(other.controller.handle({EventType::ForgetWifi}).ok && other.network.saved.name.empty(), "deletes the Wi-Fi");
  now += 1500;
  check(other.controller.restartDue(), "restarts after deleting");
}

void testStorageFailure() {
  Setup setup;
  setup.network.works = false;
  for (const EventType type : {EventType::SaveWifi, EventType::ForgetWifi}) {
    const auto result = setup.controller.handle({type, 0, {"Home", "12345678"}});
    check(!result.ok && !result.message.empty(), "reports a storage failure");
  }
  now += 10000;
  check(!setup.controller.restartDue(), "does not restart after a failure");
}

class SlowNetwork : public FakeNetwork {
 public:
  bool saveWifi(const ekg::WifiCredentials&) override {
    if (++active > 1) overlapped = true;
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    --active;
    return true;
  }

  std::atomic<int> active{0};
  std::atomic<bool> overlapped{false};
};

void testParallelEvents() {
  ekg::SimulatedSource source;
  SlowNetwork network;
  Controller controller(source, network, testClock);
  const auto save = [&controller] { controller.handle({EventType::SaveWifi, 0, {"Home", "12345678"}}); };
  std::thread web(save);
  std::thread usb(save);
  web.join();
  usb.join();
  check(!network.overlapped, "handles one event at a time");
}

}  // namespace

int main() {
  testHeartRate();
  testSamples();
  testWifi();
  testStorageFailure();
  testParallelEvents();
  return finish();
}
