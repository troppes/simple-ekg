# arduino-cli cheat sheet

Day-to-day commands for working with the ESP32 from the terminal. For the one-time toolchain install, see `hardware-test/README.md`.

Replace `<sketch-dir>` with the sketch's folder (e.g. `hardware-test/blink`) and `<N>` with your port number from `ls /dev/cu.*`.

## Find the board

```sh
ls /dev/cu.*                       # look for /dev/cu.usbserial-<N>
arduino-cli board list             # same info, plus protocol/type
```

## Compile

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 <sketch-dir>
```

## Upload ("start" new firmware)

```sh
arduino-cli upload -p /dev/cu.usbserial-<N> --fqbn esp32:esp32:esp32 <sketch-dir>
```

This also resets and starts running the new firmware immediately after flashing — no separate "start" step needed.

The web pages are part of the firmware (`live_page.h` and `setup_page.h` in `firmware/ekg/src/adapters/`), so there are no extra files to build or upload. After changing a page, compile and upload the firmware again.

## Compile + upload in one go

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 <sketch-dir> && \
arduino-cli upload -p /dev/cu.usbserial-<N> --fqbn esp32:esp32:esp32 <sketch-dir>
```

## Watch serial output

```sh
screen /dev/cu.usbserial-<N> 115200
```

Exit with `Ctrl-A` then `k`, confirm with `y`. While `screen` holds the port open, uploads from another terminal will fail with a "port busy" error — exit `screen` first.

## Stop / restart the running firmware

The ESP32 has no "stop" command — firmware just keeps running until the board loses power or is reset. To restart:

- Press the **EN/RST** button on the board, or
- Re-run the `upload` command (it resets the board as part of flashing), or
- Unplug and replug the USB-C cable.
