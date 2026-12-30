# EKG firmware

The sketch is in `ekg/`. It currently sends a **simulated** heartbeat over serial at 250 samples per second. Every line names its source, for example `SIMULATED,2048`, so simulated data can't be mistaken for a measurement.

Commands are run from the repository root. See `docs/arduino-cli.md` for finding the port.

## Compile and upload

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/ekg
arduino-cli upload -p /dev/cu.usbserial-<N> --fqbn esp32:esp32:esp32 firmware/ekg
```

## Change the simulated heart rate

Open the serial monitor, type a number from 30 to 220 and press Enter:

```sh
arduino-cli monitor -p /dev/cu.usbserial-<N> --config baudrate=115200
```

## Run the tests

These run on the computer, without an ESP32:

```sh
firmware/tests/run.sh
```

## Structure

- `ekg/src/signal_source.h`: the interface every signal source implements
- `ekg/src/simulated_source.*`: the simulated heartbeat
- Code in `ekg/src/` that doesn't need the hardware stays free of Arduino includes, so it can be tested on the computer.
