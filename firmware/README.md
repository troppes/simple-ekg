# EKG firmware

The sketch is in `ekg/`. It currently creates a **simulated** heartbeat at 250 samples per second and shows it live on a web page over Wi-Fi.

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

### Set up the Wi-Fi

1. Join the `EKG` hotspot with your phone.
2. Open `http://ekg.local/setup`.
3. Choose your Wi-Fi and enter its password. Only 2.4 GHz networks work.
4. For a fixed IP address, open "Fixed IP address" and fill it in. Choose an address your router doesn't give to other devices.

If connecting fails, the hotspot opens again and the setup page says why. The hotspot is unencrypted, so someone nearby could intercept the password while you enter it. To avoid that, use the serial commands below.

The Wi-Fi password is stored unencrypted on the ESP32 and never in this repository.

## Commands

Open the serial monitor, type a command and press Enter:

```sh
arduino-cli monitor -p /dev/cu.usbserial-<N> --config baudrate=115200
```

| Command | What it does |
|---|---|
| `status` | Shows the mode and address |
| `wifi <name>`, then `password <password>` | Saves the Wi-Fi with an automatic IP address and restarts; use only `password` for an open network |
| `forget` | Deletes the saved Wi-Fi and restarts |
| `sources` | Lists the signal sources and whether the AD8232 and its electrodes are connected |
| `raw` | Turns the raw AD8232 output on or off, for example `AD8232,2048` |
| `samples` | Turns the sample output on or off, for example `SIMULATED,2048` |
| `120` | Sets the simulated heart rate, from 30 to 220 |

## Run the tests

These run on the computer, without an ESP32. The tests of the live page need Node.js and are skipped without it.

```sh
firmware/tests/run.sh
```

## Structure

The architecture and its rules are described in `CLAUDE.md`. In `ekg/src/`:

- `core/`: logic without Arduino code, tested on the computer
  - `signal_source.h`: the interface every signal source implements
  - `simulated_source.*`: the simulated heartbeat
  - `sample_batch.*`: numbers and groups samples, and builds the messages for the browser
  - `sensor_status.*`: tells whether the sensor and its electrodes are connected
  - `event.h`: what the web page and USB can ask the controller to change
  - `usb_input.*`: turns typed lines into events
  - `wifi_form.*`, `wifi_credentials.*`, `ip_settings.*`: read and check the Wi-Fi settings
- `app/`: the controller, and the network interface it uses
- `adapters/`: the parts that need the hardware
  - `wifi_network.*`: Wi-Fi, hotspot and stored network settings
  - `web_server.*`: the web server
  - `live_page.h`, `setup_page.h`: the web pages
  - `live_stream.*`: sends samples to the browser, described in `docs/live-stream.md`
  - `ad8232.*`: the heart sensor, wired as described in `docs/ad8232.md`
  - `usb_console.*`: the serial monitor
