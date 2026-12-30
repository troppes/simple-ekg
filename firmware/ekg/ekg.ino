#include "src/adapters/ad8232.h"
#include "src/adapters/live_stream.h"
#include "src/adapters/usb_console.h"
#include "src/adapters/web_server.h"
#include "src/adapters/wifi_network.h"
#include "src/app/controller.h"
#include "src/core/sample_batch.h"
#include "src/core/simulated_source.h"

constexpr uint32_t kSampleIntervalUs = 1000000 / ekg::kSampleRateHz;

uint32_t clockMs() { return millis(); }

ekg::SimulatedSource simulatedSource;
ekg::SignalSource& signalSource = simulatedSource;
ekg::WifiNetwork network;
ekg::Controller controller(simulatedSource, network, clockMs);
ekg::Ad8232 sensor;
ekg::UsbConsole usbConsole(controller, network, sensor);
ekg::SampleBatcher batcher;
ekg::LiveStream liveStream;

uint32_t nextSampleAtUs = 0;

const char* originLabel(ekg::SignalOrigin origin) {
  return origin == ekg::SignalOrigin::Simulated ? "SIMULATED" : "SENSOR";
}

void setup() {
  Serial.begin(115200);
  Serial.printf("\n# simple-ekg, %d samples per second\n", ekg::kSampleRateHz);

  sensor.start();
  network.start();
  if (!ekg::startWebServer(controller, network, liveStream)) Serial.println("# could not start the web server");
  usbConsole.printStatus();

  nextSampleAtUs = micros();
}

void loop() {
  usbConsole.poll();
  if (controller.restartDue()) ESP.restart();

  if (static_cast<int32_t>(micros() - nextSampleAtUs) < 0) return;
  nextSampleAtUs += kSampleIntervalUs;

  const uint16_t sample = signalSource.nextSample();
  if (batcher.add(sample, signalSource.origin(), simulatedSource.heartRate())) liveStream.push(batcher.batch());
  if (controller.samplesVisible()) Serial.printf("%s,%u\n", originLabel(signalSource.origin()), sample);
  if (controller.sensorSamplesVisible()) Serial.printf("AD8232,%u\n", sensor.readRaw());
}
