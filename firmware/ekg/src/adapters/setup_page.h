#pragma once

namespace ekg {

constexpr char kSetupPage[] = R"html(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>EKG Wi-Fi setup</title>
<style>
:root { --ink: #1b2a59; --enamel: #a9c4b4; --edge: #5f8272; --line: #f3c3c8; --red: #b3202c; }
* { box-sizing: border-box; }
body { margin: 0; padding: 16px; background: var(--enamel); color: var(--ink); font: 17px/1.45 "Avenir Next", "Segoe UI", Roboto, sans-serif; }
main { max-width: 460px; margin: 0 auto; padding: 22px 20px; border: 2px solid var(--edge); background-color: #fcfdfe;
  background-image: linear-gradient(var(--line) 1px, transparent 1px), linear-gradient(90deg, var(--line) 1px, transparent 1px);
  background-size: 24px 24px; }
h1 { margin: 0 0 16px; font-size: 26px; }
h1, label, legend, .note, .choice, summary { background: #fcfdfe; }
label { display: block; margin: 16px 0 5px; font-weight: 600; width: fit-content; }
input { width: 100%; min-height: 48px; padding: 10px 12px; border: 2px solid var(--ink); border-radius: 0; background: #fff; color: inherit; font: inherit; }
button { min-height: 48px; padding: 10px 16px; border: 2px solid var(--ink); border-radius: 4px; background: #fff; color: inherit; font: inherit; font-weight: 600; }
button:disabled { opacity: .55; }
:focus-visible { outline: 3px solid var(--red); outline-offset: 2px; }
#networks { display: grid; gap: 6px; }
.choice { display: flex; justify-content: space-between; gap: 12px; width: 100%; text-align: left; overflow-wrap: anywhere; }
.choice[aria-pressed=true] { background: var(--ink); color: #fff; }
.choice small { flex: none; font-weight: 400; }
.label { margin: 0 0 16px; padding: 10px 12px; border: 2px solid var(--red); background: #fff6d8; }
.note { margin: 6px 0 0; font-size: 15px; }
details { margin-top: 20px; }
summary { min-height: 44px; padding: 8px 0; font-weight: 600; cursor: pointer; }
.actions { display: grid; gap: 10px; margin-top: 24px; }
#save { background: var(--red); border-color: var(--red); color: #fff; }
[hidden] { display: none !important; }
</style>
</head>
<body>
<main>
<h1>Wi-Fi setup</h1>
<p class="label" id="message" role="alert" hidden></p>
<form id="form">
  <div id="networks"><p class="note">Searching for Wi-Fi...</p></div>
  <button type="button" id="search" hidden>Search again</button>
  <label for="name">Wi-Fi name</label>
  <input id="name" name="name" autocomplete="off" autocapitalize="none" autocorrect="off" spellcheck="false" required>
  <p class="note">Only 2.4 GHz networks work.</p>
  <label for="password">Password</label>
  <input id="password" name="password" type="password" autocomplete="off" autocapitalize="none" maxlength="64">
  <p class="note" id="keep" hidden>Leave empty to keep the saved password.</p>
  <button type="button" id="show" aria-pressed="false">Show password</button>
  <details id="fixed">
    <summary>Fixed IP address</summary>
    <p class="note">Leave empty for an automatic address. Choose one your router doesn't give to other devices.</p>
    <label for="address">IP address</label>
    <input id="address" name="address" inputmode="decimal" placeholder="192.168.1.50" autocomplete="off">
    <label for="router">Router address</label>
    <input id="router" name="router" inputmode="decimal" placeholder="192.168.1.1" autocomplete="off">
    <label for="subnet">Subnet mask</label>
    <input id="subnet" name="subnet" inputmode="decimal" value="255.255.255.0" autocomplete="off">
  </details>
  <div class="actions">
    <button id="save">Save and connect</button>
    <button type="button" id="forget" hidden>Delete saved Wi-Fi</button>
  </div>
</form>
</main>
<script>
const $ = id => document.getElementById(id);
let savedName = "", routerEdited = false;

function show(text) { $("message").textContent = text; $("message").hidden = !text; if (text) scrollTo(0, 0); }
function nameChanged() {
  $("keep").hidden = !savedName || $("name").value !== savedName;
  for (const choice of document.querySelectorAll(".choice")) choice.setAttribute("aria-pressed", choice.dataset.name === $("name").value);
}
async function request(path, options) {
  let response;
  try { response = await fetch(path, options); } catch { throw new Error("The EKG can't be reached. Check that your phone is still connected to it."); }
  const data = await response.json().catch(() => ({}));
  if (!response.ok) throw new Error(data.error || "Something went wrong. Please try again.");
  return data;
}
function note(text) { const p = document.createElement("p"); p.className = "note"; p.textContent = text; return p; }

async function search() {
  $("search").hidden = true;
  $("networks").replaceChildren(note("Searching for Wi-Fi..."));
  try {
    const strongest = new Map();
    for (const wifi of await request("/api/networks")) {
      if (wifi.name && !(strongest.get(wifi.name)?.signal >= wifi.signal)) strongest.set(wifi.name, wifi);
    }
    const choices = [...strongest.values()].sort((a, b) => b.signal - a.signal).map(wifi => {
      const button = document.createElement("button"), details = document.createElement("small");
      button.type = "button"; button.className = "choice"; button.dataset.name = wifi.name;
      details.textContent = (wifi.signal > -60 ? "strong" : wifi.signal > -75 ? "medium" : "weak") + (wifi.secured ? "" : ", open");
      button.append(wifi.name, details);
      button.onclick = () => { $("name").value = wifi.name; nameChanged(); $("password").focus(); };
      return button;
    });
    $("networks").replaceChildren(...(choices.length ? choices : [note("No Wi-Fi found. You can type the name below.")]));
  } catch (error) {
    $("networks").replaceChildren(note("The search failed. Search again or type the name below."));
  }
  $("search").hidden = false;
  nameChanged();
}
function finished(...lines) { $("form").replaceChildren(...lines.map(note)); show(""); }

$("search").onclick = search;
$("name").oninput = nameChanged;
$("show").onclick = () => {
  const visible = $("password").type === "password";
  $("password").type = visible ? "text" : "password";
  $("show").textContent = visible ? "Hide password" : "Show password";
  $("show").setAttribute("aria-pressed", visible);
};
// Depending on the region, the number keypad has a comma instead of a dot.
$("fixed").addEventListener("input", event => {
  const field = event.target, cursor = field.selectionStart;
  if (!field.value.includes(",")) return;
  field.value = field.value.replaceAll(",", ".");
  field.setSelectionRange(cursor, cursor);
}, true);
$("router").oninput = () => { routerEdited = $("router").value !== ""; };
$("address").oninput = () => {
  const network = $("address").value.match(/^(\d+\.\d+\.\d+)\.\d+$/);
  if (!routerEdited) $("router").value = network ? network[1] + ".1" : "";
};
$("form").onsubmit = async event => {
  event.preventDefault();
  $("save").disabled = true;
  const name = $("name").value, address = $("address").value.trim();
  for (const id of ["address", "router", "subnet"]) $(id).value = $(id).value.trim();
  try {
    await request("/api/wifi", { method: "POST", headers: { "X-EKG": "1" }, body: new URLSearchParams(new FormData($("form"))) });
    finished("Saved. The EKG is restarting.", `Connect your phone to "${name}", then open http://ekg.local` + (address ? ` or http://${address}` : ""),
      "If the EKG hotspot comes back after about half a minute, join it and open this page again to see what went wrong.");
  } catch (error) { show(error.message); $("save").disabled = false; }
};
$("forget").onclick = async () => {
  if (!confirm("Delete the saved Wi-Fi?")) return;
  try {
    await request("/api/wifi", { method: "DELETE", headers: { "X-EKG": "1" } });
    finished("Deleted. The EKG is restarting and will open its own hotspot.");
  } catch (error) { show(error.message); }
};
(async () => {
  try {
    const saved = await request("/api/wifi");
    savedName = saved.name;
    $("name").value = saved.name;
    $("forget").hidden = !saved.name;
    if (saved.address) {
      for (const id of ["address", "router", "subnet"]) $(id).value = saved[id];
      $("fixed").open = routerEdited = true;
    }
    show(saved.problem);
  } catch (error) { show(error.message); }
  search();
})();
</script>
</body>
</html>
)html";

}  // namespace ekg
