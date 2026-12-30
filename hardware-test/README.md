# Hardware test: ESP32 smoke test (blink)

First check that the board, cable, drivers and toolchain all work together, before writing any EKG-specific firmware.

## Board

- **Generic ESP32 Dev Module** (ESP32-WROOM-32 DevKitC-style board)
- Chip: **ESP32-D0WD-V3** (revision v3.1), dual-core, Wi-Fi + BT
- Connects via USB-C as a USB-serial adapter. On macOS it shows up as `/dev/cu.usbserial-<N>` (the number can change between reconnects or USB ports — re-check with `ls /dev/cu.*` if uploads fail to find the port).

## Toolchain

No Arduino IDE needed. Everything is done with [`arduino-cli`](https://arduino.github.io/arduino-cli/) from the terminal, with any editor (e.g. Zed) for the sketch files.

```sh
brew install arduino-cli
```

### One-time setup: install the ESP32 core

The ESP32 core isn't in arduino-cli's default index, so Espressif's board index has to be added first:

```sh
arduino-cli config set board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
```

### Confirm the board is detected

```sh
ls /dev/cu.*                 # look for /dev/cu.usbserial-<N>
arduino-cli board list       # lists it as "Unknown" until a sketch is uploaded; that's fine
```

### Compile and upload

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 hardware-test/blink
arduino-cli upload -p /dev/cu.usbserial-<N> --fqbn esp32:esp32:esp32 hardware-test/blink
```

The upload step prints the detected chip info (type, MAC, flash) — this already confirms USB, drivers and the chip itself are all working, independent of whether the LED blinks.

### Watch the serial output

```sh
screen /dev/cu.usbserial-<N> 115200
```

(`Ctrl-A` then `k` to exit `screen`.) The sketch prints an "alive" message once per second, in case a particular board clone has no user-controllable LED to watch instead.

## Result

LED on GPIO2 blinks once per second; confirms the full chain (USB → driver → arduino-cli → compile → flash → running firmware) works end to end.
