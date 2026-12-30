// Tests the signal part of the live page, taken directly from the page the ESP32 serves.
import { readFileSync } from "node:fs";

const page = readFileSync(new URL("../ekg/src/adapters/live_page.h", import.meta.url), "utf8");
const code = page.match(/\/\/ <signal>([\s\S]*)\/\/ <\/signal>/)[1];
const { decodeMessage, Signal, RATE, DELAY } = new Function(`${code}; return { decodeMessage, Signal, RATE, DELAY };`)();

let failed = 0;
function check(condition, name) {
  console.log(`${condition ? "ok  " : "FAIL"}  ${name}`);
  if (!condition) failed++;
}
const near = (a, b) => Math.abs(a - b) < 1e-9;
const batch = (first, value = 0) => ({ first, millivolts: Array(10).fill(value) });
function filled(messages) {
  const signal = new Signal();
  for (let i = 0; i < messages; i++) signal.add(batch(i * 10, i));
  return signal;
}

// The same message as in test_sample_batch.cpp
const bytes = new Uint8Array(28);
bytes.set([1, 1, 72, 10, 4, 3, 2, 1, 0xBC, 0x0A]);
const message = decodeMessage(bytes.buffer);
check(message.first === 0x01020304 && message.heartRate === 72 && !message.simulated, "reads the header");
check(message.millivolts.length === 10 && near(message.millivolts[0], (0x0ABC - 2048) / 1365), "converts samples to millivolts");
bytes[1] = 0; bytes[2] = 0;
check(decodeMessage(bytes.buffer).simulated && decodeMessage(bytes.buffer).heartRate === null, "reads simulated signal and missing heart rate");
check(decodeMessage(bytes.buffer.slice(0, 27)) === null && decodeMessage(new ArrayBuffer(3)) === null, "rejects incomplete messages");
bytes[0] = 2;
check(decodeMessage(bytes.buffer) === null, "rejects an unknown version");

const gap = new Signal();
gap.add(batch(100, 1)); gap.add(batch(130, 2));
check(gap.at(109) === 1 && gap.at(110) === null && gap.at(129) === null && gap.at(130) === 2, "missing samples stay a gap");
check(gap.at(99) === null && gap.at(140) === null, "has no samples outside of the received ones");

const restarted = filled(5);
restarted.add(batch(0, 9));
check(restarted.first === 0 && restarted.next === 10 && restarted.at(0) === 9, "starts new paper after a restart");
const paused = filled(5);
paused.add(batch(1e6));
check(paused.first === 1e6 && paused.samples.length === 10, "starts new paper after a very long break");

const long = filled(2000);
check(long.samples.length === 30 * RATE && long.at(19999) === 1999, "keeps the latest 30 seconds");

const live = new Signal();
let largestDelay = 0;
for (let frame = 0; frame < 600; frame++) {  // 10 seconds at 60 frames per second
  while (live.next < frame / 60 * RATE) live.add(batch(live.next));
  const before = live.shown;
  live.advance(1 / 60);
  if (frame > 120) largestDelay = Math.max(largestDelay, live.next - live.shown);
  if (live.shown < before) largestDelay = Infinity;
}
check(largestDelay / RATE < .3, "stays less than 0.3 seconds behind");

const stalled = filled(20);
for (let i = 0; i < 300; i++) stalled.advance(1 / 60);
check(stalled.shown === stalled.next, "stops at the last sample when nothing arrives");
for (let i = 20; i < 100; i++) stalled.add(batch(i * 10));
stalled.advance(1 / 60);
check(stalled.next - stalled.shown === DELAY, "catches up after a stall");

process.exit(failed ? 1 : 0);
