const artwork = `  <g fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
    <path id="coach-compact-body" d="M4.5 0H188C199 10 205 25 205 40S199 70 189.5 80H4.5Q0 80 0 75.5V4.5Q0 0 4.5 0Z"/>
    <path d="M182.5 0.5C203 21 203 59 184 79.5M179.5 1.5C194 22 194 58.5 181 78.5" stroke-width="1.25"/>
    <path d="M171.5 0.5l-3-4m3 83-3 4" stroke-width="1.35"/>
    <rect x="162.5" y="-9.5" width="9" height="6" rx="2" transform="rotate(-12 167 -6.5)"/>
    <rect x="162.5" y="83.5" width="9" height="6" rx="2" transform="rotate(12 167 86.5)"/>
  </g>`;

const tires = [
  { key: "left_rear_outer", label: "Rear outer", side: "left" },
  { key: "left_rear_inner", label: "Rear inner", side: "left" },
  { key: "front_left", label: "Front left", side: "left" },
  { key: "right_rear_outer", label: "Rear outer", side: "right" },
  { key: "right_rear_inner", label: "Rear inner", side: "right" },
  { key: "front_right", label: "Front right", side: "right" },
];

const zones = ["front", "rear"];
const metrics = { hvac: ["temperature", "setpoint", "mode"], tires: ["pressure", "temperature"] };
const missingStates = new Set(["unknown", "unavailable", ""]);

const style = `
  :host { display: block; }
  ha-card {
    container-type: inline-size;
    padding: 14px 12px 15px;
    color: var(--primary-text-color);
    --coach-line: var(--mooter-coach-line, #67889f);
    --coach-fill: color-mix(in srgb, var(--coach-line) 12%, transparent);
  }
  h2 {
    margin: 0 0 12px 4px;
    font: inherit;
    font-size: 20px;
    font-weight: 400;
    line-height: 1.25;
  }
  button {
    appearance: none;
    border: 0;
    background: transparent;
    color: inherit;
    font: inherit;
    padding: 0;
    margin: 0;
    border-radius: 4px;
    cursor: pointer;
    font-variant-numeric: tabular-nums;
  }
  button:focus-visible { outline: 2px solid var(--primary-color); outline-offset: 2px; }
  button[data-missing] span[data-value] { color: var(--secondary-text-color); }
  .map { margin-inline: auto; position: relative; width: min(100%, 342px); }
  .hvac-map { width: min(100%, 328px); }
  .coach-art { display: block; width: 100%; height: auto; color: var(--coach-line); }
  .zone {
    position: absolute;
    top: 50%;
    display: grid;
    justify-items: center;
    gap: 3px;
    transform: translate(-50%, -50%);
    line-height: 1;
    width: 36%;
    text-align: center;
  }
  .zone.front { left: 65%; }
  .zone.rear { left: 26%; }
  .label { font-size: 12px; color: var(--secondary-text-color); }
  .zone .label { font-weight: 600; }
  .room, .pressure { font-weight: 600; white-space: nowrap; }
  .room { font-size: clamp(23px, 9.6cqi, 34px); line-height: 1; letter-spacing: -.045em; }
  .room .unit { font-size: .48em; font-weight: 500; letter-spacing: 0; vertical-align: .53em; }
  .setpoint { font-size: 11px; }
  .setpoint, .temperature { color: var(--secondary-text-color); }
  .mode {
    font-size: 11px;
    line-height: 1.2;
    padding: 2px 5px;
    max-width: 100%;
    background: var(--coach-fill);
    color: var(--secondary-text-color);
  }
  .mode[data-mode="heat"] { color: var(--warning-color, #a65b21); }
  .mode[data-mode="cool"] { color: var(--primary-color); }
  .readout-row { display: grid; grid-template-columns: 32% 24% 40%; text-align: center; }
  .readout-row:first-child { margin-bottom: 4px; }
  .readout-row:last-child { margin-top: 4px; }
  .readout { display: grid; justify-items: center; gap: 1px; line-height: 1.25; }
  .readout .label { font-size: 11px; }
  .pressure { font-size: clamp(16px, 5.3cqi, 21px); line-height: 1.1; }
  .pressure .unit { font-size: 11px; font-weight: 500; }
  .temperature { font-size: 12px; }
  .pressure[data-status="warning"] { color: var(--warning-color, #a65b21); }
  .pressure[data-status="critical"] { color: var(--error-color, #c62828); }
  .wheel { --wheel-color: var(--coach-line); fill: var(--wheel-color); }
  .wheel[data-status="ok"] { --wheel-color: var(--success-color, #568658); }
  .wheel[data-status="warning"] { --wheel-color: var(--warning-color, #a65b21); }
  .wheel[data-status="critical"] { --wheel-color: var(--error-color, #c62828); }
  [hidden] { display: none !important; }
  .wheel[data-status="missing"] { opacity: .65; }
  .tpms-notices { display: grid; gap: 7px; }
  .tpms-note {
    --notice-color: var(--secondary-text-color);
    display: flex;
    align-items: flex-start;
    gap: 8px;
    padding: 9px 10px;
    border-radius: 9px;
    color: var(--notice-color);
    background: color-mix(in srgb, var(--notice-color) 12%, transparent);
    font-size: 12px;
    line-height: 1.35;
  }
  .tpms-note[data-notice="normal"] {
    --notice-color: color-mix(in srgb, var(--success-color, #568658) 68%, var(--primary-text-color));
  }
  .tpms-note[data-severity="warning"] {
    --notice-color: color-mix(in srgb, var(--warning-color, #a65b21) 70%, var(--primary-text-color));
  }
  .tpms-note[data-severity="critical"] {
    --notice-color: color-mix(in srgb, var(--error-color, #c62828) 78%, var(--primary-text-color));
  }
  .tpms-note ha-icon { --mdc-icon-size: 16px; flex: 0 0 16px; }
  .tpms-note ul { list-style: none; margin: 2px 0 0; padding: 0; color: var(--primary-text-color); }
  .tpms-note li + li { margin-top: 3px; }
  .tpms-notices { margin-top: 12px; }

`;

const wheelArt = `
  <g fill="none" stroke="currentColor" stroke-width="1" stroke-linecap="round" stroke-linejoin="round">
    <path d="M28.04-17v2l10 5M89.36-17v3L64 5h-9M159.44-17v2l-12 7"/>
    <path d="M28.04 97v-2l10-5M89.36 97v-3L64 75h-9M159.44 97v-2l-12-7"/>
  </g>
  <rect class="wheel" data-wheel="left_rear_outer" x="33" y="-12" width="22" height="9" rx="2"/>
  <rect class="wheel" data-wheel="left_rear_inner" x="33" y="1" width="22" height="9" rx="2"/>
  <rect class="wheel" data-wheel="front_left" x="134" y="-8" width="25" height="10" rx="2"/>
  <rect class="wheel" data-wheel="right_rear_outer" x="33" y="83" width="22" height="9" rx="2"/>
  <rect class="wheel" data-wheel="right_rear_inner" x="33" y="70" width="22" height="9" rx="2"/>
  <rect class="wheel" data-wheel="front_right" x="134" y="78" width="25" height="10" rx="2"/>
  <path d="M37-7.5h14m-14 13h14m87-8.5h17M37 87.5h14m-14-13h14m87 8.5h17"
    fill="none" stroke="var(--card-background-color)" stroke-width=".8" stroke-linecap="round" opacity=".75"/>
`;

const zoneArt = `
  <defs><clipPath id="coach-rear"><rect width="99" height="80"/></clipPath></defs>
  <use href="#coach-compact-body" fill="var(--coach-fill)" clip-path="url(#coach-rear)"/>
  <path d="M99 3v74" fill="none" stroke="currentColor" stroke-width="1" stroke-dasharray="3 3" opacity=".6"/>
`;

function coachArt(details) {
  return `<svg class="coach-art" viewBox="-7 -17 219 114" aria-hidden="true">
    <use href="#coach-compact-body" fill="var(--coach-fill)"/>
    ${artwork}
    ${details}
  </svg>`;
}

function reading(key, metric, cssClass, label, prefix = "") {
  return `<button type="button" class="${cssClass}" data-key="${key}" data-metric="${metric}" data-label="${label}">${prefix}<span data-value>—</span><span class="unit" data-unit></span></button>`;
}

function hvacView() {
  const zoneReadouts = zones.map((key) => {
    const name = key === "front" ? "Front" : "Rear";
    return `<div class="zone ${key}" role="group" aria-label="${name} climate">
      <span class="label">${name}</span>
      ${reading(key, "temperature", "room", `${name} room temperature`)}
      ${reading(key, "setpoint", "setpoint", `${name} setpoint`, "Set ")}
      ${reading(key, "mode", "mode", `${name} selected mode`)}
    </div>`;
  });
  return `<div class="map hvac-map">${coachArt(zoneArt)}${zoneReadouts.join("")}</div>`;
}

function tireRow(side) {
  const readouts = tires.filter((tire) => tire.side === side).map(({ key, label }) => {
    const name = key.replaceAll("_", " ");
    return `<div class="readout">
      <span class="label">${label}</span>
      ${reading(key, "pressure", "pressure", `${name} pressure`)}
      ${reading(key, "temperature", "temperature", `${name} temperature`)}
    </div>`;
  });
  return `<div class="readout-row" role="group" aria-label="${side} side tires">${readouts.join("")}</div>`;
}

function numericState(entity) {
  const state = entity?.state;
  if (state == null || missingStates.has(state)) return undefined;
  const value = Number(state);
  return Number.isFinite(value) ? value : undefined;
}

const tireStatusRank = { ok: 0, missing: 1, warning: 2, critical: 3 };
const tirePairs = [
  ["front_left", "front_right"],
  ["left_rear_outer", "left_rear_inner"],
  ["right_rear_outer", "right_rear_inner"],
];

function tireName(key) {
  return key[0].toUpperCase() + key.slice(1).replaceAll("_", " ");
}

function tireReport(readings, formatPressure, formatTemperature) {
  const issues = [];
  const missing = [];
  const statuses = new Map(tires.map(({ key }) => [key, "ok"]));
  const compareChecks = new Set();

  function report(kind, text, marked) {
    issues.push({ kind, text });
    for (const key of marked) {
      if (tireStatusRank[kind] > tireStatusRank[statuses.get(key)]) statuses.set(key, kind);
    }
  }

  for (const { key } of tires) {
    const { pressure, temperature } = readings[key];
    const absent = [pressure === undefined && "pressure", temperature === undefined && "temperature"].filter(Boolean);
    const name = tireName(key);
    if (absent.length) {
      missing.push(`${name} · ${absent.join(" and ")} unavailable`);
      statuses.set(key, "missing");
    }
    if (pressure < 72 || pressure > 95) {
      const kind = pressure < 68 || pressure > 105 ? "critical" : "warning";
      const direction = pressure < 72 ? "Low" : "High";
      report(kind, `${name} · ${direction} pressure (${formatPressure.format(pressure)} psi)`, [key]);
    }
    if (temperature >= 160) {
      const kind = temperature >= 195 ? "critical" : "warning";
      report(kind, `${name} · High temperature (${formatTemperature.format(temperature)} °F)`, [key]);
    }
  }

  function compare(metric, keys, paired) {
    const available = keys.filter((key) => readings[key][metric] !== undefined);
    if (available.length < 2) return;
    const sorted = available.sort((first, second) => readings[first][metric] - readings[second][metric]);
    const low = sorted[0];
    const high = sorted.at(-1);
    const difference = readings[high][metric] - readings[low][metric];
    const pressure = metric === "pressure";
    if (difference < (pressure ? 6 : 15)) return;
    const signature = [metric, ...[low, high].sort()].join(":");
    if (compareChecks.has(signature)) return;
    compareChecks.add(signature);
    const critical = pressure ? difference >= 10 : paired && difference >= 20;
    const formatter = pressure ? formatPressure : formatTemperature;
    const unit = pressure ? "psi" : "°F";
    const marked = pressure ? [low, high] : [high];
    const description = `${pressure ? "Pressure" : "Temperature"} difference (${formatter.format(difference)} ${unit})`;
    report(critical ? "critical" : "warning", `${tireName(high)} and ${tireName(low).toLowerCase()} · ${description}`, marked);
  }

  for (const [index, pair] of tirePairs.entries()) {
    if (index > 0) compare("pressure", pair, true);
    compare("temperature", pair, true);
  }
  const allKeys = tires.map(({ key }) => key);
  compare("pressure", allKeys, false);
  compare("temperature", allKeys, false);
  issues.sort((first, second) => tireStatusRank[second.kind] - tireStatusRank[first.kind]);
  return { issues, missing, statuses };
}

const tireNotices = `
  <div class="tpms-notices" aria-live="polite">
    <div class="tpms-note" data-notice="normal" hidden>
      <ha-icon icon="mdi:check-circle-outline" aria-hidden="true"></ha-icon>
      <span>All six tires reporting · No tire warnings</span>
    </div>
    <div class="tpms-note" data-notice="issues" hidden>
      <ha-icon icon="mdi:alert-outline" aria-hidden="true"></ha-icon>
      <div><strong>Tire issues</strong><ul></ul></div>
    </div>
    <div class="tpms-note" data-notice="missing" hidden>
      <ha-icon icon="mdi:help-circle-outline" aria-hidden="true"></ha-icon>
      <div><strong>Missing readings</strong><ul></ul></div>
    </div>
  </div>
`;

function renderTireNotices(root, { issues, missing }) {
  root.querySelector('[data-notice="normal"]').hidden = issues.length > 0 || missing.length > 0;
  const issueNotice = root.querySelector('[data-notice="issues"]');
  issueNotice.dataset.severity = issues[0]?.kind ?? "";
  issueNotice.querySelector("strong").textContent = issues.length === 1 ? "Tire issue" : "Tire issues";
  for (const [key, messages] of [["issues", issues.map(({ kind, text }) => kind === "critical" ? `Critical · ${text}` : text)], ["missing", missing]]) {
    const notice = root.querySelector(`[data-notice="${key}"]`);
    notice.hidden = messages.length === 0;
    notice.querySelector("ul").replaceChildren(...messages.map((message) => {
      const item = document.createElement("li");
      item.textContent = message;
      return item;
    }));
  }
}


class MooterhomeCompactCoachCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.addEventListener("click", (event) => {
      const button = event.target.closest("button[data-key]");
      if (!button) return;
      const { key, metric } = button.dataset;
      const entities = this.config.entities[key];
      const opensThermostat = this.config.display === "hvac" && (metric === "setpoint" || metric === "mode");
      const entityId = opensThermostat ? entities.climate ?? entities[metric] : entities[metric];
      this.dispatchEvent(new CustomEvent("hass-more-info", {
        bubbles: true,
        composed: true,
        detail: { entityId },
      }));
    });
  }

  setConfig(config) {
    const display = config.display;
    if (!Object.hasOwn(metrics, display)) throw new Error("Set display to hvac or tires.");
    const keys = display === "hvac" ? zones : tires.map(({ key }) => key);
    for (const key of keys) {
      for (const metric of metrics[display]) {
        if (typeof config.entities?.[key]?.[metric] !== "string") {
          throw new Error(`Configure entities.${key}.${metric}.`);
        }
      }
    }

    this.config = config;
    const view = display === "hvac"
      ? hvacView()
      : `<div class="map">${tireRow("left")}${coachArt(wheelArt)}${tireRow("right")}</div>${tireNotices}`;
    const title = display === "hvac" ? "Front &amp; Rear HVAC" : "Tire Pressure &amp; Temperature";
    this.shadowRoot.innerHTML = `<style>${style}</style><ha-card><h2>${title}</h2>${view}</ha-card>`;
    this.readings = Array.from(this.shadowRoot.querySelectorAll("button[data-key]"), (button) => ({
      button,
      key: button.dataset.key,
      metric: button.dataset.metric,
      label: button.dataset.label,
      value: button.querySelector("[data-value]"),
      unit: button.querySelector("[data-unit]"),
    }));
    this.wheels = new Map(Array.from(this.shadowRoot.querySelectorAll("[data-wheel]"), (wheel) => [wheel.dataset.wheel, wheel]));
    this.lastStates = null;
    this.lastTireNotice = null;
    if (this.currentHass) this.renderStates();
  }

  set hass(hass) {
    this.currentHass = hass;
    if (this.config) this.renderStates();
  }

  renderStates() {
    const hass = this.currentHass;
    const language = hass.locale?.language || "en";
    const isTireDisplay = this.config.display === "tires";
    const states = this.readings.map(({ key, metric }) => hass.states[this.config.entities[key][metric]]);
    const onlineStates = isTireDisplay ? tires.map(({ key }) => hass.states[this.config.entities[key].online]?.state) : [];
    const snapshot = [...states, ...onlineStates];
    if (this.language === language && this.lastStates?.every((state, index) => state === snapshot[index])) return;
    this.lastStates = snapshot;
    const online = new Map(tires.map(({ key }, index) => [
      key,
      !this.config.entities[key]?.online || onlineStates[index] === "on",
    ]));
    this.language = language;
    const whole = new Intl.NumberFormat(language, { maximumFractionDigits: 0 });
    const pressure = new Intl.NumberFormat(language, { maximumFractionDigits: 1 });
    const tireReadings = {};
    for (const [index, reading] of this.readings.entries()) {
      const { key, metric, button, label, value, unit } = reading;
      const entity = states[index];
      let displayed = "—";
      let displayedUnit = "";
      if (metric === "mode") {
        const state = entity?.state;
        if (state != null && !missingStates.has(state)) {
          displayed = hass.formatEntityState?.(entity) || state.replaceAll("_", " ");
          displayed = displayed.charAt(0).toUpperCase() + displayed.slice(1);
          button.dataset.mode = /cool/i.test(state) ? "cool" : /heat|furnace/i.test(state) ? "heat" : "neutral";
        } else {
          button.dataset.mode = "neutral";
        }
      } else {
        const accepted = !isTireDisplay || (online.get(key) && entity?.attributes?.reading_valid !== false);
        const numeric = accepted ? numericState(entity) : undefined;
        if (isTireDisplay) (tireReadings[key] ??= {})[metric] = numeric;
        if (numeric !== undefined) {
          displayed = (metric === "pressure" ? pressure : whole).format(numeric);
          const sensorUnit = entity.attributes?.unit_of_measurement || (metric === "pressure" ? "psi" : "°F");
          displayedUnit = `${button.classList.contains("room") ? "" : " "}${sensorUnit}`;
        }
      }
      value.textContent = displayed;
      unit.textContent = displayedUnit;
      button.toggleAttribute("data-missing", displayed === "—");
      const description = displayed === "—" ? "Unavailable" : `${displayed}${displayedUnit}`;
      button.title = `${label}: ${description}`;
      button.setAttribute("aria-label", button.title);
    }

    if (isTireDisplay) {
      const report = tireReport(tireReadings, pressure, whole);
      const { statuses, issues, missing } = report;
      const signature = JSON.stringify([issues, missing]);
      if (this.lastTireNotice !== signature) {
        this.lastTireNotice = signature;
        renderTireNotices(this.shadowRoot, report);
      }
      for (const [key, wheel] of this.wheels) wheel.dataset.status = statuses.get(key);
      for (const { key, metric, button } of this.readings) {
        if (metric !== "pressure") continue;
        const status = statuses.get(key);
        button.dataset.status = status;
        if (status === "warning" || status === "critical") {
          button.title += ` · ${status}`;
          button.setAttribute("aria-label", button.title);
        }
      }
    }
  }

  getCardSize() { return this.config?.display === "tires" ? 5 : 4; }

  getGridOptions() { return { columns: 12, rows: "auto", min_columns: 8 }; }
}

if (!customElements.get("mooterhome-compact-coach-card")) {
  customElements.define("mooterhome-compact-coach-card", MooterhomeCompactCoachCard);
}

const tpmsDiagnosticMetrics = [...metrics.tires, "online"];

function rawTpmsReading(entity, metric) {
  if (metric === "online") return entity?.state ?? "Unavailable";
  // The chart uses filtered states. Show the receiver reading here, including rejected readings.
  const raw = entity?.attributes?.raw_value;
  if (raw == null || raw === "") return "Unavailable";
  const unit = entity.attributes.unit_of_measurement;
  return unit && !missingStates.has(raw) ? `${raw} ${unit}` : String(raw);
}

const tpmsDiagnosticsMarkup = `
  <style>
    :host { display: block; }
    summary {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 10px;
      min-height: 54px;
      box-sizing: border-box;
      padding: 8px 14px;
      cursor: pointer;
      list-style: none;
    }
    summary::-webkit-details-marker { display: none; }
    .title { display: block; font-weight: 500; }
    .subtitle { color: var(--secondary-text-color); font-size: 12px; }
    summary ha-icon { flex: none; color: var(--secondary-text-color); }
    details[open] summary ha-icon { transform: rotate(180deg); }
    .reading-table { padding: 0 10px 8px; }
    table { width: 100%; table-layout: fixed; border-collapse: collapse; font-size: 12px; }
    th, td { text-align: start; padding: 7px 3px; overflow-wrap: anywhere; }
    th { font-weight: 500; }
    th:first-child { width: 35%; }
    thead th:last-child { width: 17%; }
    tbody tr { border-top: 1px solid var(--divider-color); }
    td { font-variant-numeric: tabular-nums; }
  </style>
  <ha-card>
    <details>
      <summary>
        <span><span class="title">Diagnostics</span><span class="subtitle">Raw TPMS readings</span></span>
        <ha-icon icon="mdi:chevron-down" aria-hidden="true"></ha-icon>
      </summary>
      <div class="reading-table">
        <table aria-label="Raw TPMS readings">
          <thead><tr><th scope="col">Tire</th><th scope="col">Pressure</th><th scope="col">Temp.</th><th scope="col">Online</th></tr></thead>
          <tbody>
            ${tirePairs.flat().map((key) => `<tr>
              <th scope="row">${tireName(key)}</th>
              ${tpmsDiagnosticMetrics.map((metric) => `<td data-tire="${key}" data-metric="${metric}">Unavailable</td>`).join("")}
            </tr>`).join("")}
          </tbody>
        </table>
      </div>
    </details>
  </ha-card>
`;

class MooterhomeTpmsDiagnosticsCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.innerHTML = tpmsDiagnosticsMarkup;
  }

  setConfig({ entities }) {
    this.readings = Array.from(this.shadowRoot.querySelectorAll("td[data-metric]"), (cell) => {
      const { tire, metric } = cell.dataset;
      const entityId = entities?.[tire]?.[metric];
      if (typeof entityId !== "string") throw new Error(`Configure entities.${tire}.${metric}.`);
      return { cell, metric, entityId };
    });
    if (this.currentHass) this.renderStates();
  }

  set hass(hass) {
    this.currentHass = hass;
    if (this.readings) this.renderStates();
  }

  renderStates() {
    for (const { cell, metric, entityId } of this.readings) {
      const reading = rawTpmsReading(this.currentHass.states[entityId], metric);
      if (cell.textContent !== reading) cell.textContent = reading;
    }
  }

  getCardSize() { return 1; }
}

if (!customElements.get("mooterhome-tpms-diagnostics-card")) {
  customElements.define("mooterhome-tpms-diagnostics-card", MooterhomeTpmsDiagnosticsCard);
}
