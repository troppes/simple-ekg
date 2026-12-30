# simple-ekg

A self-made EKG built on an ESP32, vibe-coded but reviewed by the author.

## Hardware

- Board: Generic ESP32 Dev Module (ESP32-WROOM-32 DevKitC-style), chip ESP32-D0WD-V3 (rev v3.1)
- FQBN: `esp32:esp32:esp32`
- Connects as a USB-serial device on macOS, e.g. `/dev/cu.usbserial-<N>` — the number can change between reconnects/ports; re-check with `ls /dev/cu.*`.

## Toolchain

- No Arduino IDE. Everything goes through `arduino-cli` from the terminal.
- Editor: Zed (or any editor) for the sketch files.
- One-time toolchain setup and the first hardware smoke test are documented in `hardware-test/README.md`.
- Day-to-day compile/upload/monitor commands are in `docs/arduino-cli.md`.

## Workflow

- Commit in small, independently reviewable chunks. Don't bundle unrelated changes (e.g. firmware logic + docs + config) into one commit — split by concern. Tightly coupled additions (a sketch and the README documenting that exact sketch) can stay together.
