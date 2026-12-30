#include <string>

#include "../ekg/src/core/usb_input.h"
#include "check.h"

namespace {

using ekg::EventType;
using ekg::UsbInput;
using Type = ekg::UsbInputResult::Type;

ekg::UsbInputResult read(const std::string& line) { return UsbInput().read(line); }

bool isEvent(const ekg::UsbInputResult& result, EventType type) {
  return result.type == Type::Event && result.event.type == type;
}

void testSimpleInput() {
  const auto heartRate = read("90");
  check(isEvent(heartRate, EventType::SetHeartRate) && heartRate.event.heartRate == 90, "a number sets the heart rate");
  check(isEvent(read("samples"), EventType::ToggleSamples), "samples");
  check(isEvent(read("raw"), EventType::ToggleSensorSamples), "raw");
  check(read("sources").type == Type::Sources, "sources");
  check(isEvent(read("forget"), EventType::ForgetWifi), "forget");
  check(read("status").type == Type::Status, "status");
  for (const char* text : {"", "999", "forget me", "Status", "unknown", " status"}) {
    const auto result = read(text);
    check(result.type == Type::Message && result.message.find("invalid") == 0, ("rejects \"" + std::string(text) + "\"").c_str());
  }
}

void testWifiName() {
  const auto accepted = [](const std::string& line) { return read(line).message.find("now enter") == 0; };
  check(accepted("wifi My Home  2.4"), "accepts spaces in the name");
  check(!accepted("wifi") && !accepted("wifi "), "rejects a missing name");
  check(accepted("wifi " + std::string(32, 'a')), "accepts 32 bytes");
  check(!accepted("wifi " + std::string(33, 'a')), "rejects 33 bytes");
}

void testWifiPassword() {
  UsbInput input;
  check(input.read("password two words").type == Type::Message, "asks for the name first");
  input.read("wifi My Home  2.4");
  const auto saved = input.read("password two words");
  check(isEvent(saved, EventType::SaveWifi), "name and password save the Wi-Fi");
  check(saved.event.wifi.name == "My Home  2.4" && saved.event.wifi.password == "two words", "keeps spaces");
  check(saved.event.wifi.ip.automatic(), "uses an automatic address");

  const auto accepted = [&input](const std::string& password) {
    return isEvent(input.read("password " + password), EventType::SaveWifi);
  };
  check(isEvent(input.read("password"), EventType::SaveWifi), "no password means an open network");
  check(!accepted("1234567"), "rejects 7 characters");
  check(accepted(std::string(63, 'a')), "accepts 63 characters");
  check(accepted(std::string(64, 'f')), "accepts a 64-digit hex key");
  check(!accepted(std::string(64, 'x')), "rejects 64 other characters");
  check(!accepted(std::string(65, 'f')), "rejects 65 characters");
}

}  // namespace

int main() {
  testSimpleInput();
  testWifiName();
  testWifiPassword();
  return finish();
}
