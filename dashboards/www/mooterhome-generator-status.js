const phases = new Map([
  ["idle off", ["Idle", "idle"]],
  ["stopped", ["Idle", "idle"]],
  ["running", ["Running", "running"]],
  ["manual starting", ["Manual start in progress", "transition"]],
  ["manual stopping", ["Manual stop in progress", "transition"]],
  ["auto starting", ["Auto-start in progress", "transition"]],
  ["auto stopping", ["Auto-stop in progress", "transition"]],
  ["performing generator autostart", ["Auto-start in progress", "transition"]],
  ["performing generator autostop", ["Auto-stop in progress", "transition"]],
  ["start requested", ["Start requested", "transition"]],
  ["stop requested", ["Stop requested", "transition"]],
  ["autostart requested", ["Auto-start requested", "transition"]],
  ["autostop requested", ["Auto-stop requested", "transition"]],
  ["auto start accepted", ["Auto-start accepted", "transition"]],
  ["autostart accepted", ["Auto-start accepted", "transition"]],
  ["stop accepted", ["Stop accepted", "transition"]],
  ["will not start", ["Will not start", "fault"]],
]);

const markup = `
  <style>
    :host { display: block; }
    ha-card { display: grid; gap: 13px; padding: 15px; color: var(--primary-text-color); container-type: inline-size; }
    button {
      appearance: none;
      min-width: 0;
      margin: 0;
      border: 0;
      padding: 0;
      background: transparent;
      color: inherit;
      font: inherit;
      text-align: start;
      cursor: pointer;
    }
    button:focus-visible { outline: 2px solid var(--primary-color); outline-offset: 2px; }
    .banner {
      --generator-color: var(--secondary-text-color);
      display: flex;
      align-items: center;
      gap: 11px;
      width: 100%;
      min-height: 70px;
      box-sizing: border-box;
      padding: 10px 12px;
      border-radius: 10px;
      color: var(--generator-color);
      background: color-mix(in srgb, var(--generator-color) 13%, var(--card-background-color));
    }
    .banner[data-kind="running"] {
      --generator-color: color-mix(in srgb, var(--success-color, #438559) 72%, var(--primary-text-color));
    }
    .banner[data-kind="transition"] {
      --generator-color: color-mix(in srgb, var(--warning-color, #b36a16) 70%, var(--primary-text-color));
    }
    .banner[data-kind="fault"] {
      --generator-color: color-mix(in srgb, var(--error-color, #c62828) 78%, var(--primary-text-color));
    }
    .icon {
      display: grid;
      place-items: center;
      flex: 0 0 38px;
      height: 38px;
      border-radius: 50%;
      background: color-mix(in srgb, var(--generator-color) 12%, transparent);
    }
    ha-icon { --mdc-icon-size: 21px; }
    .copy, .detail { display: grid; gap: 3px; }
    .label { color: var(--secondary-text-color); font-size: 12px; }
    .engine, .runtime { font-size: clamp(19px, 6cqi, 24px); font-weight: 600; line-height: 1.2; }
    .details { display: grid; grid-template-columns: minmax(0, 56fr) minmax(0, 44fr); }
    .detail { padding: 0 7px 1px 8px; border-radius: 3px; align-content: start; }
    .detail + .detail { padding-inline-start: 13px; border-inline-start: 1px solid var(--divider-color); border-start-start-radius: 0; border-end-start-radius: 0; }
    .phase { font-size: 16px; line-height: 1.25; font-weight: 500; overflow-wrap: anywhere; }
    .runtime { font-variant-numeric: tabular-nums; white-space: nowrap; }
    .unit { font-size: 12px; font-weight: 500; }
  </style>
  <ha-card>
    <button type="button" class="banner" data-reading="running" data-kind="unavailable">
      <span class="icon" aria-hidden="true"><ha-icon icon="mdi:help-circle-outline"></ha-icon></span>
      <span class="copy"><span class="label">Engine state</span><span class="engine">Unavailable</span></span>
    </button>
    <div class="details">
      <button type="button" class="detail" data-reading="status">
        <span class="label">Status</span><span class="phase">Unavailable</span>
      </button>
      <button type="button" class="detail" data-reading="runtime">
        <span class="label">Total runtime</span>
        <span class="runtime"><span class="value">—</span><span class="unit"></span></span>
      </button>
    </div>
  </ha-card>
`;

function generatorStatus(raw) {
  const token = typeof raw === "string" ? raw.trim().toLowerCase().replaceAll("_", " ") : "";
  if (!token || token === "unknown" || token === "unavailable") return ["Unavailable", "unavailable"];
  return phases.get(token) ?? [raw[0].toUpperCase() + raw.slice(1).replaceAll("_", " "), "other"];
}

class MooterhomeGeneratorStatusCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.innerHTML = markup;
    const root = this.shadowRoot;
    this.banner = root.querySelector(".banner");
    this.engineLabel = root.querySelector(".engine");
    this.engineIcon = root.querySelector("ha-icon");
    this.statusButton = root.querySelector('[data-reading="status"]');
    this.phase = root.querySelector(".phase");
    this.runtimeButton = root.querySelector('[data-reading="runtime"]');
    this.runtimeValue = root.querySelector(".value");
    this.runtimeUnit = root.querySelector(".unit");
    root.addEventListener("click", (event) => {
      const key = event.target.closest("button[data-reading]")?.dataset.reading;
      if (!key || !this.entities) return;
      this.dispatchEvent(new CustomEvent("hass-more-info", {
        bubbles: true,
        composed: true,
        detail: { entityId: this.entities[key] },
      }));
    });
  }

  setConfig(config) {
    for (const key of ["running", "status", "runtime"]) {
      if (typeof config.entities?.[key] !== "string") throw new Error(`Configure entities.${key}.`);
    }
    this.entities = config.entities;
    this.lastReadings = null;
    if (this.currentHass) this.renderStates();
  }

  set hass(hass) {
    this.currentHass = hass;
    if (this.entities) this.renderStates();
  }

  renderStates() {
    const { states, locale } = this.currentHass;
    const running = states[this.entities.running]?.state;
    const rawPhase = states[this.entities.status]?.state;
    const runtime = states[this.entities.runtime];
    const language = locale?.language || "en";
    const snapshot = [running, rawPhase, runtime?.state, runtime?.attributes?.unit_of_measurement, language];
    if (this.lastReadings?.every((value, index) => value === snapshot[index])) return;
    this.lastReadings = snapshot;

    const [phaseLabel, phaseKind] = generatorStatus(rawPhase);
    const engine = running === "on" ? "Running" : running === "off" ? "Stopped" : "Unavailable";
    this.banner.dataset.kind = phaseKind === "transition" || phaseKind === "fault"
      ? phaseKind
      : engine.toLowerCase();
    this.engineLabel.textContent = engine;
    this.banner.setAttribute("aria-label", `Engine state: ${engine}`);
    const icon = this.banner.dataset.kind === "transition" ? "mdi:progress-clock"
      : this.banner.dataset.kind === "fault" ? "mdi:alert-outline"
      : running === "on" ? "mdi:pulse" : running === "off" ? "mdi:stop" : "mdi:help-circle-outline";
    this.engineIcon.setAttribute("icon", icon);
    this.phase.textContent = phaseLabel;
    this.statusButton.setAttribute("aria-label", `Status: ${phaseLabel}`);

    const raw = runtime?.state;
    const hours = typeof raw === "string" && raw.trim() ? Number(raw) : NaN;
    const valid = Number.isFinite(hours) && hours >= 0;
    const value = valid ? new Intl.NumberFormat(language, { maximumFractionDigits: 1 }).format(hours) : "—";
    const unit = valid ? ` ${runtime.attributes?.unit_of_measurement || "h"}` : "";
    this.runtimeValue.textContent = value;
    this.runtimeUnit.textContent = unit;
    this.runtimeButton.setAttribute("aria-label", `Total runtime: ${valid ? value + unit : "Unavailable"}`);
  }

  getCardSize() { return 3; }
  getGridOptions() { return { columns: 12, rows: "auto", min_columns: 8 }; }
}

if (!customElements.get("mooterhome-generator-status-card")) {
  customElements.define("mooterhome-generator-status-card", MooterhomeGeneratorStatusCard);
}

const generatorDiagnosticsMarkup = `
  <style>
    :host { display: block; }
    summary {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      min-height: 54px;
      box-sizing: border-box;
      padding: 8px 14px;
      cursor: pointer;
      list-style: none;
    }
    summary::-webkit-details-marker { display: none; }
    .title { display: block; font-weight: 500; }
    .subtitle { color: var(--secondary-text-color); font-size: 12px; }
    ha-icon { flex: none; color: var(--secondary-text-color); }
    details[open] ha-icon { transform: rotate(180deg); }
    dl { margin: 0; padding: 0 14px 5px; }
    .reading {
      display: flex;
      flex-wrap: wrap;
      justify-content: space-between;
      gap: 4px 12px;
      border-top: 1px solid var(--divider-color);
      padding: 9px 0;
    }
    dd { margin: 0; font-family: monospace; overflow-wrap: anywhere; }
  </style>
  <ha-card>
    <details>
      <summary>
        <span><span class="title">Diagnostics</span><span class="subtitle">Raw generator sensor readings</span></span>
        <ha-icon icon="mdi:chevron-down" aria-hidden="true"></ha-icon>
      </summary>
      <dl>
        <div class="reading"><dt>Generator running</dt><dd data-reading="running">Unavailable</dd></div>
        <div class="reading"><dt>Generator status</dt><dd data-reading="status">Unavailable</dd></div>
        <div class="reading"><dt>Generator runtime</dt><dd data-reading="runtime">Unavailable</dd></div>
      </dl>
    </details>
  </ha-card>
`;

class MooterhomeGeneratorDiagnosticsCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.innerHTML = generatorDiagnosticsMarkup;
    this.readings = this.shadowRoot.querySelectorAll("[data-reading]");
  }

  setConfig(config) {
    for (const { dataset: { reading } } of this.readings) {
      if (typeof config.entities?.[reading] !== "string") throw new Error(`Configure entities.${reading}.`);
    }
    this.entities = config.entities;
    if (this.currentHass) this.renderStates();
  }

  set hass(hass) {
    this.currentHass = hass;
    if (this.entities) this.renderStates();
  }

  renderStates() {
    for (const reading of this.readings) {
      const entity = this.currentHass.states[this.entities[reading.dataset.reading]];
      const state = entity?.state ?? "Unavailable";
      const unit = reading.dataset.reading === "runtime" && state !== "unavailable" && state !== "unknown"
        ? entity?.attributes?.unit_of_measurement
        : undefined;
      const value = unit ? `${state} ${unit}` : state;
      if (reading.textContent !== value) reading.textContent = value;
    }
  }

  getCardSize() { return 1; }
}

if (!customElements.get("mooterhome-generator-diagnostics-card")) {
  customElements.define("mooterhome-generator-diagnostics-card", MooterhomeGeneratorDiagnosticsCard);
}
