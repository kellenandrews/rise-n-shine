#pragma once

#include <Arduino.h>

const char WEB_PAGE[] PROGMEM = R"page(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Rise N Shine</title>
<style>
  :root { --ink: #1f1d1a; --muted: #6b665e; --line: #d9d4ca; --paper: #f6f3ed; --sun: #c2611f; }
  * { box-sizing: border-box; }
  body { margin: 0; padding: 20px 16px 40px; background: var(--paper); color: var(--ink);
         font: 16px/1.4 -apple-system, "Segoe UI", Roboto, Helvetica, Arial, sans-serif; }
  main { max-width: 440px; margin: 0 auto; }
  h1 { font-size: 15px; font-weight: 600; letter-spacing: .04em; text-transform: uppercase; color: var(--muted); margin: 0; }
  h2 { font-size: 15px; font-weight: 600; margin: 0 0 12px; }
  section { border-top: 1px solid var(--line); padding: 20px 0; }
  .clock { font-size: 64px; font-weight: 300; line-height: 1.1; margin: 8px 0 4px; font-variant-numeric: tabular-nums; }
  .facts { display: flex; gap: 16px; color: var(--muted); }
  .state { color: var(--sun); font-weight: 600; }
  label { display: flex; justify-content: space-between; align-items: center; padding: 10px 0; }
  input, select { font: inherit; color: inherit; background: #fffdf9; border: 1px solid var(--line); border-radius: 4px; padding: 6px 8px; }
  input[type=number] { width: 72px; text-align: right; }
  input[type=range] { width: 160px; accent-color: var(--sun); }
  input[type=checkbox] { width: 20px; height: 20px; accent-color: var(--sun); }
  button { font: inherit; font-weight: 600; color: #fff; background: var(--sun); border: 0; border-radius: 4px; padding: 10px 16px; }
  button.plain { color: var(--sun); background: none; border: 1px solid var(--sun); }
  .row { display: flex; align-items: center; gap: 12px; margin-top: 12px; }
  .note { color: var(--muted); font-size: 14px; }
  svg { width: 100%; height: 110px; display: block; }
  .chart-label { display: flex; justify-content: space-between; font-size: 14px; color: var(--muted); margin-top: 12px; }
  .skeleton { color: transparent; background: var(--line); border-radius: 4px; }
  [hidden] { display: none !important; }
</style>
</head>
<body>
<main>
  <h1>Rise N Shine</h1>
  <div class="clock skeleton" id="clock">00:00</div>
  <div class="facts">
    <span id="state" class="state"></span>
    <span id="temperature"></span>
    <span id="humidity"></span>
  </div>
  <div class="row" id="setClockRow" hidden>
    <button class="plain" id="setClock">Set clock from this phone</button>
  </div>

  <section>
    <h2>Alarm</h2>
    <form id="alarmForm">
      <label>On <input type="checkbox" id="enabled"></label>
      <label>Time <input type="time" id="alarmTime" required></label>
      <label>Sunrise (minutes) <input type="number" id="sunriseMinutes" min="0" max="60"></label>
      <label>Snooze (minutes) <input type="number" id="snoozeMinutes" min="1" max="30"></label>
      <label>Sound
        <select id="sound">
          <option value="1">Alarm</option>
          <option value="2">White noise</option>
          <option value="3">Rain</option>
          <option value="4">Ocean</option>
        </select>
      </label>
      <label>Volume <input type="range" id="volume" min="0" max="100"></label>
      <div class="row"><button type="submit">Save</button><span class="note" id="saved"></span></div>
    </form>
  </section>

  <section>
    <h2>Last night</h2>
    <div class="note" id="logRange"></div>
    <div class="chart-label"><span>Temperature</span><span id="temperatureRange"></span></div>
    <svg id="temperatureChart" viewBox="0 0 300 100" preserveAspectRatio="none"></svg>
    <div class="chart-label"><span>Humidity</span><span id="humidityRange"></span></div>
    <svg id="humidityChart" viewBox="0 0 300 100" preserveAspectRatio="none"></svg>
  </section>
</main>

<script>
  const byId = (id) => document.getElementById(id);
  const twoDigits = (n) => String(n).padStart(2, "0");

  function formatTime(hour, minute) {
    const suffix = hour < 12 ? "AM" : "PM";
    return (hour % 12 || 12) + ":" + twoDigits(minute) + " " + suffix;
  }

  async function getJson(url) {
    const response = await fetch(url);
    return response.json();
  }

  async function post(url, fields) {
    const response = await fetch(url, { method: "POST", body: new URLSearchParams(fields) });
    return response.json();
  }

  async function loadStatus() {
    const status = await getJson("/api/status");
    const clock = byId("clock");
    clock.classList.remove("skeleton");
    clock.textContent = status.timeSet ? formatTime(status.hour, status.minute) : "--:--";
    byId("setClockRow").hidden = status.timeSet;
    byId("state").textContent = status.state === "Idle" ? "" : status.state;
    byId("temperature").textContent = status.hasClimate ? status.temperatureF.toFixed(0) + "°F" : "";
    byId("humidity").textContent = status.hasClimate ? status.humidity.toFixed(0) + "% humidity" : "";
  }

  async function loadAlarm() {
    const alarm = await getJson("/api/alarm");
    byId("enabled").checked = alarm.enabled;
    byId("alarmTime").value = twoDigits(alarm.hour) + ":" + twoDigits(alarm.minute);
    byId("sunriseMinutes").value = alarm.sunriseMinutes;
    byId("snoozeMinutes").value = alarm.snoozeMinutes;
    byId("sound").value = alarm.sound;
    byId("volume").value = alarm.volume;
  }

  async function saveAlarm(event) {
    event.preventDefault();
    const [hour, minute] = byId("alarmTime").value.split(":");
    await post("/api/alarm", {
      hour, minute,
      enabled: byId("enabled").checked ? 1 : 0,
      sunriseMinutes: byId("sunriseMinutes").value,
      snoozeMinutes: byId("snoozeMinutes").value,
      sound: byId("sound").value,
      volume: byId("volume").value,
    });
    byId("saved").textContent = "Saved";
    setTimeout(() => (byId("saved").textContent = ""), 2000);
    loadStatus();
  }

  async function setClockFromPhone() {
    await post("/api/time", { seconds: Math.floor(Date.now() / 1000) });
    loadStatus();
  }

  function drawChart(svgId, rangeId, values, unit) {
    const svg = byId(svgId);
    if (values.length < 2) {
      svg.innerHTML = "";
      byId(rangeId).textContent = "";
      return;
    }
    const low = Math.min(...values);
    const high = Math.max(...values);
    const spread = high - low || 1;
    const points = values.map((value, i) => {
      const x = (i / (values.length - 1)) * 300;
      const y = 95 - ((value - low) / spread) * 90;
      return x.toFixed(1) + "," + y.toFixed(1);
    });
    svg.innerHTML = '<polyline fill="none" stroke="#c2611f" stroke-width="2" ' +
                    'vector-effect="non-scaling-stroke" points="' + points.join(" ") + '"/>';
    byId(rangeId).textContent = low.toFixed(0) + unit + " to " + high.toFixed(0) + unit;
  }

  async function loadLog() {
    const readings = await getJson("/api/log");
    if (readings.length === 0) {
      byId("logRange").textContent = "No readings yet";
    } else {
      const first = readings[0];
      const last = readings[readings.length - 1];
      byId("logRange").textContent = formatTime(first.hour, first.minute) + " to " + formatTime(last.hour, last.minute);
    }
    drawChart("temperatureChart", "temperatureRange", readings.map((r) => r.temperatureF), "°F");
    drawChart("humidityChart", "humidityRange", readings.map((r) => r.humidity), "%");
  }

  byId("alarmForm").addEventListener("submit", saveAlarm);
  byId("setClock").addEventListener("click", setClockFromPhone);

  loadStatus();
  loadAlarm();
  loadLog();
  setInterval(loadStatus, 5000);
  setInterval(loadLog, 60000);
</script>
</body>
</html>
)page";
