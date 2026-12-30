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

## Architecture

The firmware uses ports and adapters with one controller. Everything is under `firmware/ekg/src/`.

```
 web page ─┐                          ┌─> storage
           ├─ event ─> controller ────┤
 USB ──────┘        (owns the state)  └─> Wi-Fi

 sensor ── samples ──> queue ──> live view / recording
```

| Folder | Contains | May use |
|---|---|---|
| `core/` | Heartbeat, filters, heart rate, states, input checks | Nothing else, no Arduino code |
| `app/` | The controller and the interfaces it needs | `core` |
| `adapters/` | Sensor, Wi-Fi, storage, web, USB | `core`, `app` |
| `ekg.ino` | Creates the parts and connects them | Everything |

1. Logic goes in `core/` and is tested on the computer with `firmware/tests/run.sh`.
2. Only the controller changes state. The web page and USB send events and never change anything themselves; they may read directly.
3. Samples never go through the controller. They have their own queue, so control can't delay the signal.
4. Sampling never waits for Wi-Fi, storage or the phone.
5. Hardware is accessed through an interface when it needs to be swapped or tested, not by default.

The queue, storage, filters and recording don't exist yet; they come with their tickets.

## Workflow

- Commit in small, independently reviewable chunks. Don't bundle unrelated changes (e.g. firmware logic + docs + config) into one commit — split by concern. Tightly coupled additions (a sketch and the README documenting that exact sketch) can stay together.
