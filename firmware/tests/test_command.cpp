#include <string>

#include "../ekg/src/core/command.h"
#include "check.h"

namespace {

using ekg::CommandType;
using ekg::parseCommand;

void testHeartRate() {
  const auto command = parseCommand("90");
  check(command.type == CommandType::HeartRate && command.heartRate == 90, "a number sets the heart rate");
  check(parseCommand("999").type == CommandType::Invalid, "rejects a heart rate out of range");
}

void testSimpleCommands() {
  check(parseCommand("status").type == CommandType::Status, "status");
  check(parseCommand("samples").type == CommandType::ToggleSamples, "samples");
  check(parseCommand("forget").type == CommandType::ForgetWifi, "forget");
  for (const char* text : {"", "forget me", "Status", "unknown", " status"}) {
    check(parseCommand(text).type == CommandType::Invalid, ("rejects \"" + std::string(text) + "\"").c_str());
  }
}

void testWifiName() {
  const auto command = parseCommand("wifi My Home  2.4");
  check(command.type == CommandType::WifiName && command.argument == "My Home  2.4", "keeps spaces in the name");
  check(parseCommand("wifi").type == CommandType::Invalid, "rejects a missing name");
  check(parseCommand("wifi ").type == CommandType::Invalid, "rejects an empty name");
  check(parseCommand("wifi " + std::string(32, 'a')).type == CommandType::WifiName, "accepts 32 bytes");
  check(parseCommand("wifi " + std::string(33, 'a')).type == CommandType::Invalid, "rejects 33 bytes");
}

void testWifiPassword() {
  const auto command = parseCommand("password two words");
  check(command.type == CommandType::WifiPassword && command.argument == "two words", "keeps spaces in the password");
  const auto open = parseCommand("password");
  check(open.type == CommandType::WifiPassword && open.argument.empty(), "no password means an open network");
  check(parseCommand("password 1234567").type == CommandType::Invalid, "rejects 7 characters");
  check(parseCommand("password " + std::string(63, 'a')).type == CommandType::WifiPassword, "accepts 63 characters");
  check(parseCommand("password " + std::string(64, 'f')).type == CommandType::WifiPassword, "accepts a 64-digit hex key");
  check(parseCommand("password " + std::string(64, 'x')).type == CommandType::Invalid, "rejects 64 other characters");
  check(parseCommand("password " + std::string(65, 'f')).type == CommandType::Invalid, "rejects 65 characters");
}

}  // namespace

int main() {
  testHeartRate();
  testSimpleCommands();
  testWifiName();
  testWifiPassword();
  return finish();
}
