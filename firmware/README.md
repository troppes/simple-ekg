# EKG firmware

The sketch is in `ekg/`. It currently creates a **simulated** heartbeat at 250 samples per second and serves a placeholder page over Wi-Fi.

Commands are run from the repository root. See `docs/arduino-cli.md` for finding the port.

## Compile and upload

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/ekg
arduino-cli upload -p /dev/cu.usbserial-<N> --fqbn esp32:esp32:esp32 firmware/ekg
```

## Wi-Fi and hotspot

On startup, the ESP32 searches for the saved Wi-Fi for up to about 3 seconds. If it finds it, it takes up to 20 seconds to connect. If it isn't found, can't be joined, or nothing is saved, the ESP32 opens its own `EKG` hotspot. It only chooses at startup, so restart it to switch.

| Mode | Address |
|---|---|
| Wi-Fi | `http://ekg.local`, or the IP address shown by `status` |
| Hotspot | `http://192.168.4.1` |

The hotspot has no password, so the device works without a computer. Anyone nearby can join it and open the page. If the phone says the network has no internet, choose to stay connected.

The Wi-Fi password is stored unencrypted on the ESP32 and never in this repository.

## Commands

Open the serial monitor, type a command and press Enter:

```sh
arduino-cli monitor -p /dev/cu.usbserial-<N> --config baudrate=115200
```

| Command | What it does |
|---|---|
| `status` | Shows the mode and address |
| `wifi <name>`, then `password <password>` | Saves the Wi-Fi and restarts; use only `password` for an open network |
| `forget` | Deletes the saved Wi-Fi and restarts |
| `samples` | Turns the sample output on or off, for example `SIMULATED,2048` |
| `120` | Sets the simulated heart rate, from 30 to 220 |

## Run the tests

These run on the computer, without an ESP32:

```sh
firmware/tests/run.sh
```

## Structure

- `ekg/src/signal_source.h`: the interface every signal source implements
- `ekg/src/simulated_source.*`: the simulated heartbeat
- `ekg/src/device_network.*`: Wi-Fi, hotspot and stored network details
- `ekg/src/wifi_credentials.*`: checks Wi-Fi details
- `ekg/src/web_server.*`: the web server
- `ekg/src/command.*`: the serial commands
- Code in `ekg/src/` that doesn't need the hardware stays free of Arduino includes, so it can be tested on the computer.
