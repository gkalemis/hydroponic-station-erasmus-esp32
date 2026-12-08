#pragma once

const char DASHBOARD_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Hydroponic Station</title>
<style>
  :root { color-scheme: light; font-family: system-ui, sans-serif; color: #172f29; background: #edf4f0; }
  body { max-width: 62rem; margin: auto; padding: 1.5rem; }
  h1 { margin: 0; font-size: clamp(1.7rem, 5vw, 2.8rem); }
  h2 { margin: 0 0 .75rem; font-size: 1.1rem; }
  p { color: #3e5b51; }
  main { display: grid; grid-template-columns: repeat(auto-fit, minmax(min(100%, 16rem), 1fr)); gap: .9rem; }
  section { background: white; border: 1px solid #c9dcd3; border-radius: .8rem; padding: 1rem; }
  dl { margin: 0; }
  dl > div { display: flex; justify-content: space-between; gap: .5rem; padding: .3rem 0; }
  dd { margin: 0; text-align: right; font-weight: 650; font-variant-numeric: tabular-nums; }
  [data-alert="true"] { color: #a63023; }
</style>
</head>
<body>
<h1>Hydroponic Station</h1>
<p id="connection" role="status">Connecting to station…</p>
<main id="groups"></main>
<p id="compensation"></p>
<script>
const groups = [
  ["Air", [["Temperature", "airTempC", " °C"], ["Humidity", "humidityPct", " %"]]],
  ["Reservoir", [["Water temperature", "waterTempC", " °C"],
    ["Level", "waterLevelOk", ""], ["Pump command", "pumpCommand", ""]]],
  ["Water quality", [["TDS", "tdsPpm", " ppm"], ["Estimated EC", "ecUsCm", " µS/cm"],
    ["pH", "ph", ""], ["Probe voltage", "phMv", " mV"]]],
  ["Light spectrum (raw)", ["Violet", "Blue", "Green", "Yellow", "Orange", "Red"]
    .map(name => [name, name.toLowerCase(), ""])]
];
const fields = new Map();
for (const [title, readings] of groups) {
  const section = document.createElement("section");
  const heading = document.createElement("h2");
  heading.textContent = title;
  const list = document.createElement("dl");
  for (const [label, key, unit] of readings) {
    const row = document.createElement("div");
    const term = document.createElement("dt");
    const value = document.createElement("dd");
    term.textContent = label;
    value.textContent = "Waiting";
    row.append(term, value);
    list.append(row);
    fields.set(key, { value, unit });
  }
  section.append(heading, list);
  document.getElementById("groups").append(section);
}

async function refresh() {
  const connection = document.getElementById("connection");
  const compensation = document.getElementById("compensation");
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 4000);
  try {
    const response = await fetch("/api/readings", { cache: "no-store", signal: controller.signal });
    if (!response.ok) throw new Error("HTTP error");
    const data = await response.json();
    for (const [key, { value, unit }] of fields) {
      const reading = data[key];
      const status = reading?.status;
      const isLow = key === "waterLevelOk" && status === "ok" && reading.value === 0;
      value.dataset.alert = isLow || status === "unavailable" || status === "stale";
      if (key === "pumpCommand") value.textContent = data.pumpCommand === "off" ? "Off" : "Unknown";
      else if (status !== "ok") value.textContent = { waiting: "Waiting", stale: "Stale" }[status] || "Unavailable";
      else if (key === "waterLevelOk") value.textContent = isLow ? "Low / open" : "OK";
      else value.textContent = reading.value + unit;
    }
    const temp = data.compensation;
    compensation.textContent = temp
      ? "TDS and pH compensation temperature " + temp.waterTempC + " °C (" +
          (temp.fallback ? "fallback" : "water probe") + ")"
      : "Waiting for compensation temperature";
    connection.textContent = "Live · Updated " + new Date().toLocaleTimeString();
    connection.dataset.alert = false;
  } catch {
    connection.textContent = "Station unreachable · Reconnecting…";
    connection.dataset.alert = true;
    compensation.textContent = "";
    for (const { value } of fields.values()) {
      value.textContent = "—";
      value.dataset.alert = false;
    }
  } finally {
    clearTimeout(timeout);
    setTimeout(refresh, 2000);
  }
}
refresh();
</script>
</body>
</html>)HTML";
