# Live stream

The ESP32 sends the signal to the browser over WebSocket.

## Connect

1. Get the token: `GET /api/live-token`. It changes with every restart.
2. Open a WebSocket to `/live`.
3. Send the token as a text message. Samples start right after that. A wrong token closes the connection.

The token keeps other websites from reading the signal through your browser. It is not a login: anyone on the same network can open the page.

## Messages

Each message is binary and holds 10 samples, which is 40 ms at 250 samples per second. Numbers are little-endian.

| Byte | Type | Content |
|---|---|---|
| 0 | uint8 | Version, currently 1 |
| 1 | uint8 | Source: 0 = simulated, 1 = sensor |
| 2 | uint8 | Heart rate in beats per minute, 0 = not available |
| 3 | uint8 | Number of samples |
| 4 to 7 | uint32 | Number of the first sample since the start |
| 8 onward | uint16 each | Samples, 0 to 4095 |

2048 is the zero line, and 1365 steps are about 1 mV.

## Gaps

If the first sample number isn't the one you expected, samples are missing. This happens when a phone is too slow, because the ESP32 skips it instead of waiting. Show missing samples as a gap, and never connect them with a line.

A lower number than before means that the ESP32 has restarted.
