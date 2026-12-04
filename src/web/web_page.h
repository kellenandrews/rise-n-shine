#pragma once

#include <Arduino.h>

const char WEB_PAGE[] PROGMEM = R"page(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>Rise N Shine</title>
<style>
  :root {
    --bg: #f2f2f7; --cell: #ffffff; --fill: #e5e5ea; --text: #000000; --secondary: #8a8a8e;
    --separator: #c6c6c8; --accent: #ff9500; --on: #34c759; --track: #e9e9eb; --danger: #ff3b30;
  }
  @media (prefers-color-scheme: dark) {
    :root {
      --bg: #000000; --cell: #1c1c1e; --fill: #2c2c2e; --text: #ffffff; --secondary: #8e8e93;
      --separator: #38383a; --accent: #ff9f0a; --on: #30d158; --track: #39393d; --danger: #ff453a; color-scheme: dark;
    }
  }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  body { margin: 0; background: var(--bg); color: var(--text);
         font: 17px/1.3 -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
         padding: max(12px, env(safe-area-inset-top)) max(16px, env(safe-area-inset-right))
                  40px max(16px, env(safe-area-inset-left)); }
  main { max-width: 480px; margin: 0 auto; }
  button { font: inherit; color: inherit; background: none; border: 0; padding: 0; cursor: pointer; }
  [hidden] { display: none !important; }

  .top { display: flex; justify-content: space-between; align-items: center; min-height: 32px; }
  .now { color: var(--secondary); font-size: 15px; font-variant-numeric: tabular-nums; }
  .add { color: var(--accent); font-size: 32px; font-weight: 300; line-height: 1; width: 44px; height: 44px; text-align: right; }
  .add:disabled { color: var(--secondary); cursor: default; }
  h1 { font-size: 34px; font-weight: 700; margin: 2px 0 16px; letter-spacing: .01em; }
  h2 { font-size: 13px; font-weight: 400; text-transform: uppercase; letter-spacing: .04em;
       color: var(--secondary); margin: 28px 16px 6px; }

  .group { background: var(--cell); border-radius: 10px; overflow: hidden; }
  .row { display: flex; align-items: center; justify-content: space-between; gap: 12px;
         min-height: 44px; padding: 10px 16px; width: 100%; text-align: left; }
  .row + .row { border-top: 1px solid var(--separator); }
  .value { color: var(--secondary); font-variant-numeric: tabular-nums; }
  .link { color: var(--accent); }
  .delete { color: var(--danger); justify-content: center; text-align: center; }
  .empty { color: var(--secondary); justify-content: center; }

  .alarm { padding: 12px 16px; }
  .row.alarm + .row.alarm { border-top: 1px solid var(--separator); }
  .alarm button { flex: 1; text-align: left; }
  .alarm-time { font-size: 60px; font-weight: 200; line-height: 1; font-variant-numeric: tabular-nums; }
  .ampm { font-size: 30px; font-weight: 300; margin-left: 2px; }
  .alarm-label { font-size: 15px; margin-top: 4px; }
  .alarm.off .alarm-time, .alarm.off .alarm-label { color: var(--secondary); }

  .switch { position: relative; width: 51px; height: 31px; flex: none; }
  .switch input { position: absolute; inset: 0; opacity: 0; margin: 0; cursor: pointer; z-index: 1; }
  .switch span { position: absolute; inset: 0; background: var(--track); border-radius: 31px; transition: background .2s; }
  .switch span::after { content: ""; position: absolute; top: 2px; left: 2px; width: 27px; height: 27px;
                        border-radius: 50%; background: #ffffff; transition: transform .2s; }
  .switch input:checked + span { background: var(--on); }
  .switch input:checked + span::after { transform: translateX(20px); }
  .switch input:focus-visible + span { outline: 2px solid var(--accent); outline-offset: 2px; }

  .ringing { text-align: center; padding: 24px 16px 20px; margin-bottom: 20px; }
  .ring-title { font-size: 20px; font-weight: 600; }
  .ring-time { font-size: 15px; color: var(--secondary); margin-top: 4px; }
  .ring-buttons { display: flex; gap: 12px; margin-top: 20px; }
  .big { flex: 1; font-weight: 600; padding: 14px; border-radius: 12px; }
  .big.snooze { background: var(--accent); color: #000000; }
  .big.stop { background: var(--fill); }

  .chart { padding: 12px 16px; }
  .chart + .chart { border-top: 1px solid var(--separator); }
  .chart-head { display: flex; justify-content: space-between; font-size: 15px; }
  .chart svg { width: 100%; height: 80px; display: block; margin-top: 8px; }
  .chart polyline { fill: none; stroke: var(--accent); stroke-width: 2; vector-effect: non-scaling-stroke; }

  .skeleton { color: transparent !important; background: var(--fill); border-radius: 6px; }

  .backdrop { position: fixed; inset: 0; background: rgba(0, 0, 0, .4); display: flex; align-items: flex-end; z-index: 10; }
  .sheet { background: var(--bg); width: 100%; max-width: 480px; margin: 0 auto; border-radius: 12px 12px 0 0;
           padding: 0 16px max(24px, env(safe-area-inset-bottom)); max-height: 92vh; overflow-y: auto;
           animation: rise .25s ease-out; }
  @keyframes rise { from { transform: translateY(100%); } }
  @media (prefers-reduced-motion: reduce) { .sheet { animation: none; } .switch span, .switch span::after { transition: none; } }
  .sheet-bar { display: flex; justify-content: space-between; align-items: center; height: 56px; }
  .sheet-bar strong { font-weight: 600; }
  .sheet-bar button { color: var(--accent); }
  .sheet-bar .save { font-weight: 600; }
  .wheel { display: block; width: 100%; margin: 8px 0 24px; font: inherit; font-size: 40px; font-weight: 300;
           text-align: center; color: var(--text); background: var(--cell); border: 0; border-radius: 10px; padding: 16px; }
  select { font: inherit; color: var(--secondary); background: none; border: 0; text-align: right; text-align-last: right; }
  input[type=range] { width: 55%; accent-color: var(--accent); }
</style>
</head>
<body>
<main>
  <div class="top">
    <span class="now" id="now"></span>
    <button class="add" id="addAlarm" aria-label="Add alarm">+</button>
  </div>
  <h1>Alarm</h1>

  <section class="group ringing" id="ringing" hidden>
    <div class="ring-title" id="ringTitle"></div>
    <div class="ring-time" id="ringTime"></div>
    <div class="ring-buttons">
      <button class="big snooze" id="snooze">Snooze</button>
      <button class="big stop" id="stop">Stop</button>
    </div>
  </section>

  <div class="group" id="alarmList">
    <div class="row empty"><span class="skeleton">No Alarms</span></div>
  </div>

  <h2>Sleep sound</h2>
  <div class="group">
    <label class="row">Sound
      <select id="sleepTrack">
        <option value="11">White noise</option><option value="12">Brown noise</option>
        <option value="13">Rain</option><option value="14">Ocean</option>
        <option value="15">Pink noise</option><option value="16">Fan</option>
        <option value="17">Thunderstorm</option><option value="18">Crickets</option>
      </select>
    </label>
    <label class="row">Volume <input type="range" id="sleepVolume" min="0" max="100" value="30"></label>
    <button class="row link" id="sleepToggle">Play</button>
    <div class="row empty" id="sleepNeedsCard" hidden>Needs the SD card</div>
  </div>

  <h2>Test alarm</h2>
  <div class="group">
    <label class="row">Sound
      <select id="testSound">
        <option value="1">Morning Joy</option><option value="2">Soft Plucks</option>
        <option value="3">Lo-fi</option><option value="4">Dreamcore</option><option value="5">Chime</option>
      </select>
    </label>
    <label class="row">Volume <input type="range" id="testVolume" min="0" max="100" value="80"></label>
    <button class="row link" id="testAlarm">Ring in 10 seconds</button>
  </div>

  <h2>Bedroom</h2>
  <div class="group" id="bedroom">
    <div class="row"><span>Temperature</span><span class="value skeleton" id="temperature">68°F</span></div>
    <div class="row"><span>Humidity</span><span class="value skeleton" id="humidity">40%</span></div>
  </div>

  <h2>Last night</h2>
  <div class="group" id="lastNight">
    <div class="row" id="noReadings" hidden><span class="value">No readings yet</span></div>
    <div class="chart" id="temperatureBlock">
      <div class="chart-head"><span>Temperature</span><span class="value" id="temperatureRange"></span></div>
      <svg id="temperatureChart" viewBox="0 0 300 100" preserveAspectRatio="none"></svg>
    </div>
    <div class="chart" id="humidityBlock">
      <div class="chart-head"><span>Humidity</span><span class="value" id="humidityRange"></span></div>
      <svg id="humidityChart" viewBox="0 0 300 100" preserveAspectRatio="none"></svg>
    </div>
  </div>
</main>

<div class="backdrop" id="sheet" hidden>
  <form class="sheet" id="alarmForm">
    <div class="sheet-bar">
      <button type="button" id="cancel">Cancel</button>
      <strong id="sheetTitle">Edit Alarm</strong>
      <button type="submit" class="save">Save</button>
    </div>
    <input type="time" class="wheel" id="alarmTime" required>
    <div class="group">
      <label class="row">Sunrise
        <select id="sunriseMinutes">
          <option value="0">Off</option><option value="5">5 min</option><option value="10">10 min</option>
          <option value="15">15 min</option><option value="20">20 min</option><option value="30">30 min</option>
          <option value="45">45 min</option><option value="60">60 min</option>
        </select>
      </label>
      <label class="row">Snooze
        <select id="snoozeMinutes">
          <option value="1">1 min</option><option value="5">5 min</option><option value="9">9 min</option>
          <option value="10">10 min</option><option value="15">15 min</option><option value="20">20 min</option>
          <option value="30">30 min</option>
        </select>
      </label>
      <label class="row">Sound
        <select id="sound">
          <option value="1">Morning Joy</option><option value="2">Soft Plucks</option>
          <option value="3">Lo-fi</option><option value="4">Dreamcore</option><option value="5">Chime</option>
        </select>
      </label>
      <label class="row">Volume <input type="range" id="volume" min="0" max="100"></label>
    </div>
    <div class="group" style="margin-top: 24px">
      <button type="button" class="row delete" id="deleteAlarm">Delete Alarm</button>
    </div>
  </form>
</div>

<script>
  const byId = (id) => document.getElementById(id);
  const twoDigits = (n) => String(n).padStart(2, "0");

  const MAX_ALARMS = 10;
  let alarms = [];
  let status = null;
  let editing = -1;   // which alarm the sheet is editing; -1 is a new one

  function clockParts(hour, minute) {
    return { clock: (hour % 12 || 12) + ":" + twoDigits(minute), amPm: hour < 12 ? "AM" : "PM" };
  }

  function formatTime(hour, minute) {
    const parts = clockParts(hour, minute);
    return parts.clock + " " + parts.amPm;
  }

  async function request(url, fields) {
    const options = fields ? { method: "POST", body: new URLSearchParams(fields) } : {};
    const response = await fetch(url, options);
    return response.json();
  }

  function alarmFields(id, settings) {
    return {
      id, hour: settings.hour, minute: settings.minute, enabled: settings.enabled ? 1 : 0,
      sunriseMinutes: settings.sunriseMinutes, snoozeMinutes: settings.snoozeMinutes,
      sound: settings.sound, volume: settings.volume,
    };
  }

  // ---------- alarm list ----------

  function alarmRow(settings, id) {
    const parts = clockParts(settings.hour, settings.minute);
    const row = document.createElement("div");
    row.className = "row alarm" + (settings.enabled ? "" : " off");

    const open = document.createElement("button");
    open.setAttribute("aria-label", "Edit " + formatTime(settings.hour, settings.minute) + " alarm");
    open.innerHTML = '<div class="alarm-time">' + parts.clock + '<span class="ampm">' + parts.amPm + '</span></div>' +
                     '<div class="alarm-label">' + (settings.sunriseMinutes > 0 ? "Alarm, " + settings.sunriseMinutes + " min sunrise" : "Alarm") + '</div>';
    open.addEventListener("click", () => openSheet(id));

    const toggle = document.createElement("label");
    toggle.className = "switch";
    toggle.innerHTML = '<input type="checkbox" aria-label="Alarm on"' + (settings.enabled ? " checked" : "") + '><span></span>';
    toggle.querySelector("input").addEventListener("change", (event) => {
      saveAlarm(id, { ...settings, enabled: event.target.checked });
    });

    row.append(open, toggle);
    return row;
  }

  function showAlarms() {
    const list = byId("alarmList");
    list.innerHTML = "";
    const byTime = alarms.map((settings, id) => ({ settings, id }))
                         .sort((a, b) => (a.settings.hour * 60 + a.settings.minute) - (b.settings.hour * 60 + b.settings.minute));
    for (const { settings, id } of byTime) list.append(alarmRow(settings, id));
    if (alarms.length === 0) list.innerHTML = '<div class="row empty">No Alarms</div>';
    byId("addAlarm").disabled = alarms.length >= MAX_ALARMS;
  }

  async function loadAlarms() {
    alarms = await request("/api/alarms");
    showAlarms();
  }

  async function saveAlarm(id, settings) {
    await setClockIfNeeded();
    alarms = await request("/api/alarms", alarmFields(id, settings));
    showAlarms();
    loadStatus();
  }

  async function deleteAlarm() {
    closeSheet();
    alarms = await request("/api/alarms/delete", { id: editing });
    showAlarms();
    loadStatus();
  }

  // ---------- edit sheet ----------

  function selectValue(select, value, label) {
    if (![...select.options].some((option) => option.value === String(value))) {
      select.add(new Option(label, value));
    }
    select.value = value;
  }

  function newAlarm() {
    const hour = status && status.timeSet ? status.hour : 7;
    const minute = status && status.timeSet ? status.minute : 0;
    return { hour, minute, enabled: true, sunriseMinutes: 30, snoozeMinutes: 9, sound: 1, volume: 60 };
  }

  function openSheet(id) {
    editing = id;
    const settings = id >= 0 ? alarms[id] : newAlarm();
    byId("sheetTitle").textContent = id >= 0 ? "Edit Alarm" : "Add Alarm";
    byId("deleteAlarm").parentElement.hidden = id < 0;
    byId("alarmTime").value = twoDigits(settings.hour) + ":" + twoDigits(settings.minute);
    selectValue(byId("sunriseMinutes"), settings.sunriseMinutes, settings.sunriseMinutes + " min");
    selectValue(byId("snoozeMinutes"), settings.snoozeMinutes, settings.snoozeMinutes + " min");
    byId("sound").value = settings.sound;
    byId("volume").value = settings.volume;
    byId("sheet").hidden = false;
  }

  function closeSheet() {
    byId("sheet").hidden = true;
  }

  async function saveSheet(event) {
    event.preventDefault();
    const [hour, minute] = byId("alarmTime").value.split(":").map(Number);
    closeSheet();
    await saveAlarm(editing, {
      hour, minute, enabled: true,
      sunriseMinutes: Number(byId("sunriseMinutes").value),
      snoozeMinutes: Number(byId("snoozeMinutes").value),
      sound: Number(byId("sound").value),
      volume: Number(byId("volume").value),
    });
  }

  // ---------- status ----------

  function showRinging() {
    const card = byId("ringing");
    const alarm = alarms[status.active];
    card.hidden = status.state === "Idle" || (!alarm && !status.testing);
    if (card.hidden) return;

    if (status.testing) {
      byId("ringTitle").textContent = "Test alarm";
      byId("ringTime").textContent = "Wave, block the sensor, or tap Stop";
      byId("snooze").hidden = false;
      return;
    }

    const alarmTime = formatTime(alarm.hour, alarm.minute);
    const titles = { Sunrise: "Sunrise", Ringing: "Alarm", Snoozed: "Snoozed" };
    const details = { Sunrise: "Rings at " + alarmTime, Ringing: alarmTime, Snoozed: alarm.snoozeMinutes + " min snooze" };
    byId("ringTitle").textContent = titles[status.state];
    byId("ringTime").textContent = details[status.state];
    byId("snooze").hidden = status.state !== "Ringing";
  }

  function showBedroom() {
    for (const id of ["temperature", "humidity"]) byId(id).classList.remove("skeleton");
    byId("temperature").textContent = status.hasClimate ? status.temperatureF.toFixed(0) + "°F" : "--";
    byId("humidity").textContent = status.hasClimate ? status.humidity.toFixed(0) + "%" : "--";
  }

  // The clock has no time until it gets it from WiFi or a phone, so give it this phone's time.
  async function setClockIfNeeded() {
    if (status && status.timeSet) return;
    await request("/api/time", { seconds: Math.floor(Date.now() / 1000) });
    status = await request("/api/status");
  }

  // ---------- sleep sound ----------

  function showSleepSound() {
    const playing = status.sleepTrack > 0;
    byId("sleepToggle").textContent = playing ? "Stop" : "Play";
    byId("sleepToggle").hidden = !status.sleepSoundsWork;
    byId("sleepNeedsCard").hidden = status.sleepSoundsWork;
    if (playing && document.activeElement !== byId("sleepTrack")) byId("sleepTrack").value = status.sleepTrack;
  }

  async function playSleepSound() {
    status = await request("/api/sleep", { track: byId("sleepTrack").value, volume: byId("sleepVolume").value });
    showSleepSound();
  }

  async function toggleSleepSound() {
    if (status.sleepTrack > 0) status = await request("/api/sleep/stop", {});
    else return playSleepSound();
    showSleepSound();
  }

  // Changing the sound or volume while one is playing switches to it right away.
  function changeSleepSound() {
    if (status && status.sleepTrack > 0) playSleepSound();
  }

  async function loadStatus() {
    status = await request("/api/status");
    await setClockIfNeeded();
    byId("now").textContent = status.timeSet ? formatTime(status.hour, status.minute) : "";
    showRinging();
    showSleepSound();
    showBedroom();
  }

  async function press(url) {
    await request(url, {});
    loadStatus();
  }

  // ---------- test alarm ----------

  async function startTestAlarm() {
    const button = byId("testAlarm");
    await request("/api/test-alarm", { sound: byId("testSound").value, volume: byId("testVolume").value });
    button.disabled = true;
    for (let seconds = 10; seconds > 0; seconds--) {
      button.textContent = "Ringing in " + seconds + "...";
      await new Promise((done) => setTimeout(done, 1000));
    }
    button.textContent = "Ring in 10 seconds";
    button.disabled = false;
    loadStatus();
  }

  // ---------- last night ----------

  function drawChart(name, values, unit) {
    const svg = byId(name + "Chart");
    const low = Math.min(...values);
    const high = Math.max(...values);
    const spread = high - low || 1;
    const points = values.map((value, i) => {
      const x = (i / (values.length - 1)) * 300;
      const y = 95 - ((value - low) / spread) * 90;
      return x.toFixed(1) + "," + y.toFixed(1);
    });
    svg.innerHTML = '<polyline points="' + points.join(" ") + '"/>';
    byId(name + "Range").textContent = low.toFixed(0) + unit + " to " + high.toFixed(0) + unit;
  }

  async function loadLog() {
    const readings = await request("/api/log");
    const enough = readings.length >= 2;
    byId("noReadings").hidden = enough;
    byId("temperatureBlock").hidden = !enough;
    byId("humidityBlock").hidden = !enough;
    if (!enough) return;
    drawChart("temperature", readings.map((r) => r.temperatureF), "°F");
    drawChart("humidity", readings.map((r) => r.humidity), "%");
  }

  // ---------- start ----------

  byId("addAlarm").addEventListener("click", () => openSheet(-1));
  byId("deleteAlarm").addEventListener("click", deleteAlarm);
  byId("cancel").addEventListener("click", closeSheet);
  byId("sheet").addEventListener("click", (event) => { if (event.target === byId("sheet")) closeSheet(); });
  byId("alarmForm").addEventListener("submit", saveSheet);
  byId("sleepToggle").addEventListener("click", toggleSleepSound);
  byId("sleepTrack").addEventListener("change", changeSleepSound);
  byId("sleepVolume").addEventListener("change", changeSleepSound);
  byId("snooze").addEventListener("click", () => press("/api/snooze"));
  byId("stop").addEventListener("click", () => press("/api/stop"));
  byId("testAlarm").addEventListener("click", startTestAlarm);

  loadAlarms().then(loadStatus);
  loadLog();
  setInterval(loadStatus, 3000);
  setInterval(loadLog, 60000);
</script>
</body>
</html>
)page";
