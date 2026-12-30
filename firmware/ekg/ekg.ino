#include "src/core/command.h"
#include "src/adapters/device_network.h"
#include "src/core/simulated_source.h"
#include "src/adapters/web_server.h"

constexpr uint32_t kSampleIntervalUs = 1000000 / ekg::kSampleRateHz;
constexpr size_t kMaxLineLength = 80;

ekg::SimulatedSource simulatedSource;
ekg::SignalSource& signalSource = simulatedSource;

uint32_t nextSampleAtUs = 0;
bool printSamples = false;
std::string newWifiName;

const char* originLabel(ekg::SignalOrigin origin) {
  return origin == ekg::SignalOrigin::Simulated ? "SIMULATED" : "SENSOR";
}

void printStatus() {
  const ekg::NetworkStatus status = ekg::networkStatus();
  switch (status.mode) {
    case ekg::NetworkMode::Wifi:
      Serial.printf("# mode: Wi-Fi \"%s\"\n", status.name.c_str());
      break;
    case ekg::NetworkMode::Hotspot:
      Serial.printf("# mode: hotspot \"%s\", no password\n", status.name.c_str());
      break;
    case ekg::NetworkMode::Offline:
      Serial.println("# mode: offline, could not open the hotspot");
      return;
  }
  Serial.printf("# open http://ekg.local or http://%s\n", status.address.c_str());
}

void restartIf(bool stored) {
  if (!stored) {
    Serial.println("# could not store the change");
    return;
  }
  Serial.println("# stored, restarting");
  Serial.flush();
  ESP.restart();
}

void run(const ekg::Command& command) {
  switch (command.type) {
    case ekg::CommandType::HeartRate:
      simulatedSource.setHeartRate(command.heartRate);
      Serial.printf("# heart rate set to %d bpm\n", command.heartRate);
      break;
    case ekg::CommandType::Status:
      printStatus();
      break;
    case ekg::CommandType::ToggleSamples:
      printSamples = !printSamples;
      break;
    case ekg::CommandType::WifiName:
      newWifiName = command.argument;
      Serial.println("# now enter: password <password>, or just password for an open network");
      break;
    case ekg::CommandType::WifiPassword:
      if (newWifiName.empty()) {
        Serial.println("# enter wifi <name> first");
      } else {
        restartIf(ekg::saveWifi({newWifiName, command.argument}));
      }
      break;
    case ekg::CommandType::ForgetWifi:
      restartIf(ekg::forgetWifi());
      break;
    case ekg::CommandType::Invalid:
      Serial.printf("# invalid, use: status, samples, wifi <name>, password <password>, forget, or a heart rate from %d to %d\n",
                    ekg::kMinHeartRate, ekg::kMaxHeartRate);
      break;
  }
}

void readCommands() {
  static std::string line;

  while (Serial.available() > 0) {
    const char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line.size() <= kMaxLineLength) line += c;
      continue;
    }
    if (line.size() > kMaxLineLength) {
      run({});
    } else if (!line.empty()) {
      run(ekg::parseCommand(line));
    }
    line.clear();
  }
}

void setup() {
  Serial.begin(115200);
  Serial.printf("\n# simple-ekg, %d samples per second\n", ekg::kSampleRateHz);

  ekg::startNetwork();
  if (!ekg::startWebServer()) Serial.println("# could not start the web server");
  printStatus();

  nextSampleAtUs = micros();
}

void loop() {
  readCommands();
  ekg::restartIfScheduled();

  if (static_cast<int32_t>(micros() - nextSampleAtUs) < 0) return;
  nextSampleAtUs += kSampleIntervalUs;

  const uint16_t sample = signalSource.nextSample();
  if (printSamples) Serial.printf("%s,%u\n", originLabel(signalSource.origin()), sample);
}
