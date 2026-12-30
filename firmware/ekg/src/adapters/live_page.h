#pragma once

namespace ekg {

// The look comes from design/live-view-mockup.html, the messages from docs/live-stream.md.
constexpr char kLivePage[] = R"html(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>EKG</title>
<link rel="icon" href="data:,">
<style>
:root { --enamel: #a9c4b4; --edge: #4d6f60; --paper: #fbfcfd; --ink: #16244f; --red: #b3202c; --deep: #741019; --label: #fff3c9; }
* { box-sizing: border-box; min-width: 0; }
html { color-scheme: light; background: var(--enamel); }
body { margin: 0; color: var(--ink); background: var(--enamel); font: 17px/1.4 "Avenir Next", "Segoe UI", Roboto, sans-serif; }
:focus-visible { outline: 3px solid var(--ink); outline-offset: 3px; }

.machine { display: grid; grid-template: "plate" auto "paper" minmax(0, 1fr) "panel" auto / minmax(0, 1fr); height: 100vh; height: 100svh; min-height: 420px; }
.plate { grid-area: plate; display: flex; align-items: center; justify-content: space-between; padding: 6px 16px; }
.plate h1 { margin: 0; font-size: 22px; font-weight: 700; }
.plate a { display: flex; align-items: center; min-height: 44px; padding: 0 10px; color: inherit; font-weight: 600; text-underline-offset: 4px; text-decoration-thickness: 1px; }

.window { grid-area: paper; position: relative; border-block: 7px solid var(--edge); background: var(--paper); overflow: hidden; }
canvas { position: absolute; inset: 0; width: 100%; height: 100%; }
.labels { position: absolute; inset: 30px auto auto 16px; display: grid; gap: 12px; justify-items: start; max-width: calc(100% - 32px); }
.labels p { margin: 0; padding: 7px 14px; background: var(--label); border: 1px solid #c9b26a; font-weight: 600; transform: rotate(-1.2deg); }
.labels .alert { padding: 12px 16px; background: #fff; border: 3px solid var(--red); color: var(--deep); font-size: 20px; transform: rotate(.8deg); }
.labels small { display: block; font-size: 15px; font-weight: 500; color: var(--ink); }
[hidden] { display: none !important; }

.panel { grid-area: panel; display: flex; align-items: center; padding: 18px 20px 22px; border-top: 2px solid #cfe0d6; }
.rate { display: flex; align-items: flex-end; gap: 10px; }
.counter { display: flex; padding: 6px; gap: 3px; border-radius: 6px; background: #1d2a26; }
.drum { width: 46px; height: 72px; overflow: hidden; border-radius: 2px; background: #f4f2e8; }
.drum div { transition: transform .45s cubic-bezier(.3, 1.3, .6, 1); }
.drum span { display: block; height: 72px; font: 700 62px/72px "Avenir Next Condensed", "Roboto Condensed", sans-serif-condensed, "Arial Narrow", sans-serif; text-align: center; color: #15201c; }
.rate p { margin: 0 0 4px; font-weight: 600; line-height: 1.2; }

@media (orientation: landscape) and (max-height: 600px) {
  .machine { grid-template: "paper plate" auto "paper panel" minmax(0, 1fr) / minmax(0, 1fr) 218px; min-height: 260px; }
  .window { border-block: 0; border-right: 7px solid var(--edge); }
  .plate { padding: 8px 6px 0 14px; }
  .panel { justify-content: center; padding: 8px 12px 14px; border: 0; }
  .drum { width: 40px; height: 58px; } .drum span { height: 58px; line-height: 58px; font-size: 50px; }
}
@media (prefers-reduced-motion: reduce) { .drum div { transition: none; } }
</style>
</head>
<body>
<main class="machine">
  <header class="plate"><h1>EKG</h1><a href="/setup">Wi-Fi</a></header>
  <section class="window" aria-label="Live EKG">
    <canvas id="paper" role="img" aria-label="EKG trace on moving paper, 25 mm per second and 10 mm per millivolt"></canvas>
    <div class="labels">
      <p id="simulated" hidden>Simulated signal</p>
      <p id="connecting" role="status">Connecting...</p>
      <p class="alert" id="lost" role="alert" hidden>Connection lost<small>Trying to reconnect.</small></p>
    </div>
  </section>
  <section class="panel">
    <div class="rate">
      <div class="counter" id="counter" role="img" aria-label="Heart rate not available"></div>
      <p>beats<br>per min</p>
    </div>
  </section>
</main>
<script>
// Tested in tests/test_live_page.mjs
// <signal>
const RATE = 250, KEPT_SAMPLES = 30 * RATE;
const DELAY = .2 * RATE;  // hides small differences in how fast messages arrive
const MAX_BEHIND = .5 * RATE;

function decodeMessage(buffer) {
  const data = new DataView(buffer);
  if (data.byteLength < 8 || data.getUint8(0) !== 1) return null;
  const count = data.getUint8(3);
  if (data.byteLength !== 8 + 2 * count) return null;
  return {
    simulated: data.getUint8(1) === 0,
    heartRate: data.getUint8(2) || null,
    first: data.getUint32(4, true),
    millivolts: Array.from({ length: count }, (_, i) => (data.getUint16(8 + 2 * i, true) - 2048) / 1365),
  };
}

// The received samples by number. Missing samples are null and must never be drawn over.
class Signal {
  first = 0;
  samples = [];
  shown = 0;  // the sample under the pen, moves smoothly between messages

  get next() { return this.first + this.samples.length; }
  at(number) { return this.samples[number - this.first] ?? null; }

  add(message) {
    const missing = message.first - this.next;
    // Start new paper after a restart of the EKG or a very long break.
    if (!this.samples.length || missing < 0 || missing > KEPT_SAMPLES) {
      this.first = message.first;
      this.samples = [];
      this.shown = message.first;
    } else {
      for (let i = 0; i < missing; i++) this.samples.push(null);
    }
    this.samples.push(...message.millivolts);
    const extra = this.samples.length - KEPT_SAMPLES;
    if (extra > 0) { this.samples.splice(0, extra); this.first += extra; }
  }

  advance(seconds) {
    const behind = this.next - DELAY - this.shown;
    if (behind > MAX_BEHIND) return this.catchUp();
    const speed = 1 + Math.max(-.1, Math.min(.1, behind / RATE));
    this.shown = Math.min(this.next, this.shown + seconds * RATE * speed);
  }
  catchUp() { this.shown = Math.max(this.shown, this.next - DELAY); }
}
// </signal>

const $ = id => document.getElementById(id);
const MM_PER_SECOND = 25, MM_PER_MV = 10;
const LOST_AFTER_MS = 1500, RECONNECT_AFTER_MS = 8000, RETRY_MS = 1000;
const signal = new Signal();

// Paper
const canvas = $("paper"), pen = canvas.getContext("2d");
let width, height, mm, tile, dpr;
function measure() {
  dpr = devicePixelRatio || 1;
  width = canvas.clientWidth; height = canvas.clientHeight;
  canvas.width = width * dpr; canvas.height = height * dpr;
  const size = Math.round(Math.min(7, Math.max(4.6, height / 58)) * 5 * dpr);
  mm = size / 5 / dpr;
  const square = document.createElement("canvas"), g = square.getContext("2d");
  const thin = Math.max(1, Math.round(dpr / 2)), thick = Math.max(1, Math.round(dpr));
  square.width = square.height = size;
  g.fillStyle = "#fbfcfd"; g.fillRect(0, 0, size, size);
  g.fillStyle = "#f8d9dd";
  for (let i = 1; i < 5; i++) {
    const at = Math.round(i * size / 5);
    g.fillRect(at, 0, thin, size); g.fillRect(0, at, size, thin);
  }
  g.fillStyle = "#e99aa5"; g.fillRect(0, 0, size, thick); g.fillRect(0, 0, thick, size);
  tile = { size, pattern: pen.createPattern(square, "repeat") };
  draw();
}
function draw() {
  if (!width || !height) return;
  const now = signal.shown, perSample = MM_PER_SECOND * mm / RATE;
  const penX = width - Math.max(46, width * .13), zero = Math.round(height * .56 / (5 * mm)) * 5 * mm;
  const oldest = now - penX / perSample;
  const x = number => penX - (now - number) * perSample;
  const y = millivolts => zero - millivolts * MM_PER_MV * mm;

  pen.setTransform(1, 0, 0, 1, 0, 0);
  const shift = Math.round(x(0) * dpr) % tile.size;
  pen.translate(shift, 0);
  pen.fillStyle = tile.pattern;
  pen.fillRect(-shift, 0, canvas.width, canvas.height);
  pen.setTransform(dpr, 0, 0, dpr, 0, 0);

  // Printed along the edge of the paper, like on real EKG paper
  const step = 5 * RATE;
  pen.font = "600 13px 'Avenir Next', 'Segoe UI', Roboto, sans-serif";
  pen.fillStyle = "#a8404e";
  for (let i = Math.floor(oldest / step - 1) * step; x(i) < width; i += step) pen.fillText("25 mm/s   10 mm/mV", x(i) + 6, 19);

  pen.lineWidth = 2.4; pen.lineJoin = "round"; pen.strokeStyle = "#16244f"; pen.beginPath();
  let last = null;
  for (let i = Math.max(signal.first, Math.floor(oldest) - 1); i <= now; i++) {
    const value = signal.at(i);
    if (value !== null) last === null ? pen.moveTo(x(i), y(value)) : pen.lineTo(x(i), y(value));
    last = value;
  }
  pen.stroke();

  // The arm comes in from the machine on the right; it lifts when there is nothing to draw
  const tip = last === null ? zero - 14 : y(last);
  pen.lineCap = "round"; pen.lineWidth = 5; pen.strokeStyle = "#4d6f60";
  pen.beginPath(); pen.moveTo(width + 6, zero + 26); pen.lineTo(penX + 9, tip + 1); pen.stroke();
  pen.lineCap = "butt"; pen.fillStyle = "#16244f";
  pen.beginPath(); pen.moveTo(penX, tip); pen.lineTo(penX + 12, tip - 5); pen.lineTo(penX + 12, tip + 6); pen.fill();
}

// Counter
const digits = [...Array(10).keys(), "-"];
$("counter").innerHTML = [0, 1, 2].map(() => `<div class="drum" aria-hidden="true"><div><span></span>${digits.map(d => `<span>${d}</span>`).join("")}</div></div>`).join("");
let shownRate;
function showRate(value) {
  if (value === shownRate) return;
  shownRate = value;
  const text = value === null ? " --" : String(value).padStart(3);
  document.querySelectorAll(".drum > div").forEach((drum, i) => {
    const row = text[i] === " " ? 0 : text[i] === "-" ? 11 : +text[i] + 1;
    drum.style.transform = `translateY(${-row * 100 / 12}%)`;
  });
  $("counter").setAttribute("aria-label", value === null ? "Heart rate not available" : `Heart rate ${value} beats per minute`);
}

// Connection
let attempt = 0, socket = null, startedAt = 0, receivedAt = null;
async function connect() {
  const mine = ++attempt, isCurrent = () => mine === attempt;
  const retry = () => { if (isCurrent()) setTimeout(() => { if (isCurrent()) connect(); }, RETRY_MS); };
  startedAt = performance.now();
  if (socket) socket.close();
  socket = null;
  try {
    const response = await fetch("/api/live-token", { cache: "no-store" });
    if (!response.ok) throw new Error(`The EKG answered with ${response.status}`);
    const token = await response.text();
    if (!isCurrent()) return;
    socket = new WebSocket(`ws://${location.host}/live`);
    socket.binaryType = "arraybuffer";
    socket.onopen = event => event.target.send(token);
    socket.onmessage = event => { if (isCurrent()) receive(event.data); };
    socket.onclose = retry;
  } catch (error) {
    console.warn("Could not connect, trying again.", error);
    retry();
  }
}
function receive(data) {
  const message = data instanceof ArrayBuffer ? decodeMessage(data) : null;
  if (!message) return;
  receivedAt = performance.now();
  signal.add(message);
  $("simulated").hidden = !message.simulated;
  showRate(message.heartRate);
  showConnection();
}
function showConnection() {
  const lost = receivedAt !== null && performance.now() - receivedAt > LOST_AFTER_MS;
  $("connecting").hidden = receivedAt !== null;
  if ($("lost").hidden === lost) $("lost").hidden = !lost;
  if (lost) showRate(null);
}
// A phone doesn't always notice that the connection is gone.
function checkConnection() {
  showConnection();
  if (performance.now() - Math.max(startedAt, receivedAt ?? 0) > RECONNECT_AFTER_MS) connect();
}

// With reduced motion the paper moves on once every two seconds.
const calm = matchMedia("(prefers-reduced-motion: reduce)");
let before = null, waited = 0;
function frame(at) {
  const seconds = before === null ? 0 : (at - before) / 1000;
  before = at;
  waited += seconds;
  if (!calm.matches) { signal.advance(seconds); draw(); }
  else if (waited >= 2) { waited = 0; signal.catchUp(); draw(); }
  requestAnimationFrame(frame);
}

showRate(null);
new ResizeObserver(measure).observe(canvas);
measure();
setInterval(checkConnection, 500);
document.addEventListener("visibilitychange", () => { if (!document.hidden) checkConnection(); });
connect();
requestAnimationFrame(frame);
</script>
</body>
</html>
)html";

}  // namespace ekg
