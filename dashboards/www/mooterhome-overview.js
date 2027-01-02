const cardStyles = `
  <style>
    :host {
      display: block;
      --coach-accent: color-mix(in srgb, var(--primary-color) 75%, var(--primary-text-color));
    }
    ha-card { color: var(--primary-text-color); container-type: inline-size; }
    button {
      appearance: none;
      border: 0;
      margin: 0;
      padding: 0;
      background: transparent;
      color: inherit;
      font: inherit;
      text-align: start;
      cursor: pointer;
    }
    button:focus-visible, .mode:focus-within {
      outline: 2px solid var(--primary-color);
      outline-offset: 2px;
    }
    button:disabled { cursor: default; }
    .icon {
      display: grid;
      place-items: center;
      flex: 0 0 38px;
      height: 38px;
      border-radius: 50%;
      background: color-mix(in srgb, var(--coach-accent) 12%, transparent);
      color: var(--coach-accent);
    }
    .icon ha-icon { --mdc-icon-size: 21px; }
    .label, .error { font-size: 12px; color: var(--secondary-text-color); }
    .error { margin: 0; color: var(--error-color, var(--primary-text-color)); }
    .error:empty { display: none; }
  </style>
`;

function openDetails(card, entityId) {
  card.dispatchEvent(new CustomEvent("hass-more-info", {
    bubbles: true,
    composed: true,
    detail: { entityId },
  }));
}

function available(state) {
  return Boolean(state && state !== "unknown" && state !== "unavailable");
}

class MooterhomeCoachStatusCard extends HTMLElement {
  constructor() {
    super();
    const root = this.attachShadow({ mode: "open" });
    root.innerHTML = cardStyles + `
      <style>
        ha-card { display: grid; gap: 15px; padding: 15px; }
        .mode {
          position: relative;
          display: flex;
          align-items: center;
          gap: 11px;
          min-height: 74px;
          box-sizing: border-box;
          padding: 11px 12px;
          border-radius: 10px;
          color: var(--coach-accent);
          background: color-mix(in srgb, var(--coach-accent) 11%, var(--card-background-color));
        }
        .mode select {
          position: absolute;
          inset: 0;
          width: 100%;
          height: 100%;
          opacity: 0;
          cursor: pointer;
          font-size: 16px;
        }
        .mode select:disabled { cursor: default; }
        .mode:has(select:disabled) { color: var(--secondary-text-color); }
        .mode-copy { display: grid; gap: 2px; margin-inline-end: auto; }
        .mode-value { font-size: clamp(19px, 7cqi, 24px); font-weight: 600; line-height: 1.1; }
        .chevron { flex: none; --mdc-icon-size: 18px; }
        .mode:has(select:disabled) .chevron { visibility: hidden; }
        .metrics {
          display: grid;
          grid-template-columns: repeat(3, minmax(0, 1fr));
          /* Match the Power card’s label, gap, and responsive voltage line. */
          min-height: calc(22px + 1.15 * clamp(21px, 8cqi, 28px));
        }
        .metric {
          display: grid;
          align-content: start;
          gap: 2px;
          padding-inline: clamp(5px, 2.6cqi, 11px) 3px;
          border-radius: 3px;
        }
        .metric + .metric {
          border-inline-start: 1px solid var(--divider-color);
          border-start-start-radius: 0;
          border-end-start-radius: 0;
        }
        .value { font-size: clamp(14px, 4.8cqi, 19px); font-weight: 600; line-height: 1.2; overflow-wrap: anywhere; }
        .value[data-active="true"] { color: var(--coach-accent); }
        .value[data-unavailable="true"] { color: var(--secondary-text-color); }
      </style>
      <ha-card>
        <label class="mode">
          <span class="icon" aria-hidden="true"><ha-icon icon="mdi:rv-truck"></ha-icon></span>
          <span class="mode-copy" aria-hidden="true">
            <span class="label">Coach mode</span>
            <span class="mode-value">Unavailable</span>
          </span>
          <ha-icon class="chevron" icon="mdi:chevron-down" aria-hidden="true"></ha-icon>
          <select aria-label="Coach mode" disabled></select>
        </label>
        <div class="metrics">
          <button type="button" class="metric" data-key="ignition">
            <span class="label">Ignition</span><span class="value">Unavailable</span>
          </button>
          <button type="button" class="metric" data-key="driving">
            <span class="label">Driving</span><span class="value">Unavailable</span>
          </button>
          <button type="button" class="metric" data-key="generator">
            <span class="label">Generator</span><span class="value">Unavailable</span>
          </button>
        </div>
        <p class="error" role="status"></p>
      </ha-card>
    `;
    this.select = root.querySelector("select");
    this.modeValue = root.querySelector(".mode-value");
    this.metrics = [...root.querySelectorAll(".metric")];
    this.error = root.querySelector(".error");
    this.select.addEventListener("change", () => this.changeMode());
    for (const button of this.metrics) {
      button.addEventListener("click", () => openDetails(this, this.entities[button.dataset.key]));
    }
  }

  setConfig(config) {
    for (const name of ["mode", "ignition", "driving", "generator"]) {
      if (!config.entities?.[name]) throw new Error(`Configure entities.${name}.`);
    }
    this.entities = config.entities;
    this.render();
  }

  set hass(hass) {
    this.currentHass = hass;
    this.render();
  }

  async changeMode() {
    const entityId = this.entities.mode;
    const mode = this.currentHass.states[entityId];
    const option = this.select.value;
    if (this.pending || !available(mode?.state) || !mode.attributes?.options?.includes(option)) return;
    this.error.textContent = "";
    this.pending = true;
    this.render();
    try {
      await this.currentHass.callService("input_select", "select_option", { option }, { entity_id: entityId });
    } catch {
      this.error.textContent = "Home Assistant could not change coach mode.";
    } finally {
      this.pending = false;
      this.render();
    }
  }

  render() {
    if (!this.entities || !this.currentHass) return;
    const states = this.currentHass.states;
    const mode = states[this.entities.mode];
    const options = mode?.attributes?.options ?? [];
    const optionsKey = JSON.stringify(options);
    if (this.optionsKey !== optionsKey) {
      this.optionsKey = optionsKey;
      this.select.replaceChildren(...options.map((option) => new Option(option, option)));
    }
    if (this.select.value !== mode?.state) this.select.value = mode?.state ?? "";
    this.select.disabled = Boolean(this.pending || !available(mode?.state) || !options.length);
    this.modeValue.textContent = available(mode?.state) ? mode.state : "Unavailable";

    for (const button of this.metrics) {
      const state = states[this.entities[button.dataset.key]]?.state;
      const value = button.querySelector(".value");
      value.textContent = available(state) ? ({ on: "On", off: "Off" }[state] ?? state) : "Unavailable";
      value.dataset.active = String(state === "on" || state === "Driving");
      value.dataset.unavailable = String(!available(state));
    }
  }

  getCardSize() { return 3; }
  getGridOptions() { return { columns: 12, rows: "auto", min_columns: 8 }; }
}

const doorStates = {
  locked: ["Locked", "mdi:lock", ["unlock"]],
  unlocked: ["Unlocked", "mdi:lock-open-variant", ["lock"]],
  locking: ["Locking…", "mdi:lock-clock", []],
  unlocking: ["Unlocking…", "mdi:lock-clock", []],
  jammed: ["Jammed", "mdi:lock-alert", []],
  open: ["Open", "mdi:lock-open-variant", ["lock"]],
  opening: ["Opening…", "mdi:lock-open-variant", []],
};

class MooterhomeDoorCard extends HTMLElement {
  constructor() {
    super();
    const root = this.attachShadow({ mode: "open" });
    root.innerHTML = cardStyles + `
      <style>
        .row { display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: 8px 12px; padding: 15px; min-height: 46px; }
        .status { display: flex; align-items: center; gap: clamp(7px, 2.8cqi, 12px); border-radius: 6px; }
        .copy { display: grid; gap: 2px; }
        .name { font-size: 14px; font-weight: 600; white-space: nowrap; }
        .state { color: var(--coach-accent); font-size: 16px; font-weight: 600; }
        .state[data-neutral="true"] { color: var(--secondary-text-color); }
        .actions { display: flex; gap: 8px; margin-inline-start: auto; }
        .actions button {
          min-width: clamp(52px, 17cqi, 70px);
          min-height: 42px;
          padding-inline: clamp(7px, 3.5cqi, 16px);
          border: 1px solid color-mix(in srgb, var(--coach-accent) 25%, var(--card-background-color));
          border-radius: 7px;
          background: color-mix(in srgb, var(--coach-accent) 8%, var(--card-background-color));
          color: var(--coach-accent);
          text-align: center;
          font-size: 13px;
          font-weight: 600;
        }
        .actions button:hover:not(:disabled) {
          background: color-mix(in srgb, var(--coach-accent) 15%, var(--card-background-color));
        }
        .actions button:disabled {
          border-color: transparent;
          background: color-mix(in srgb, var(--secondary-text-color) 9%, var(--card-background-color));
          color: var(--disabled-text-color);
        }
        .error { margin: 0 15px 12px; }
      </style>
      <ha-card>
        <div class="row">
          <button type="button" class="status">
            <span class="icon" aria-hidden="true"><ha-icon icon="mdi:lock-outline"></ha-icon></span>
            <span class="copy"><span class="name">Motorhome Door</span><span class="state">Unavailable</span></span>
          </button>
          <div class="actions">
            <button type="button" data-service="lock" disabled>Lock</button>
            <button type="button" data-service="unlock" disabled>Unlock</button>
          </div>
        </div>
        <p class="error" role="status"></p>
      </ha-card>
    `;
    this.stateText = root.querySelector(".state");
    this.icon = root.querySelector("ha-icon");
    this.error = root.querySelector(".error");
    this.actions = [...root.querySelectorAll(".actions button")];
    root.querySelector(".status").addEventListener("click", () => openDetails(this, this.entityId));
    for (const button of this.actions) {
      button.addEventListener("click", () => this.sendCommand(button.dataset.service));
    }
  }

  setConfig(config) {
    if (!config.entity) throw new Error("Configure a door lock entity.");
    this.entityId = config.entity;
    this.render();
  }

  set hass(hass) {
    this.currentHass = hass;
    this.render();
  }

  async sendCommand(service) {
    const [,, commands] = this.currentState();
    if (this.pending || !commands.includes(service)) return;
    const lock = this.currentHass.states[this.entityId];
    if (lock.attributes?.code_format) {
      openDetails(this, this.entityId);
      return;
    }
    this.error.textContent = "";
    this.pending = service;
    this.render();
    try {
      await this.currentHass.callService("lock", service, {}, { entity_id: this.entityId });
    } catch {
      this.error.textContent = "Home Assistant could not send the door command.";
    } finally {
      this.pending = null;
      this.render();
    }
  }

  currentState() {
    const state = this.currentHass?.states[this.entityId]?.state;
    return doorStates[state] ?? ["Unavailable", "mdi:lock-outline", []];
  }

  render() {
    const [label, icon, commands] = this.currentState();
    this.stateText.textContent = this.pending ? "Sending command…" : label;
    this.stateText.dataset.neutral = String(!commands.length || Boolean(this.pending));
    this.icon.setAttribute("icon", icon);
    for (const button of this.actions) {
      button.disabled = Boolean(this.pending || !commands.includes(button.dataset.service));
    }
  }

  getCardSize() { return 2; }
  getGridOptions() { return { columns: 12, rows: "auto", min_columns: 8 }; }
}

const gaugeColors = {
  red: "var(--error-color, #e45555)",
  yellow: "var(--warning-color, #ffb928)",
  green: "var(--success-color, #44995f)",
};
const gaugeRadius = 38;
const gaugeAngle = (percent) => (154 + 232 * percent / 100) * Math.PI / 180;

function gaugePoint(percent, radius = gaugeRadius) {
  const angle = gaugeAngle(percent);
  return [50 + radius * Math.cos(angle), 45 + radius * Math.sin(angle)];
}

function gaugeArc(start, end) {
  return `M ${gaugePoint(start).join(" ")} A ${gaugeRadius} ${gaugeRadius} 0 ${end - start > 180 / 232 * 100 ? 1 : 0} 1 ${gaugePoint(end).join(" ")}`;
}

class MooterhomeTankGaugeCard extends HTMLElement {
  constructor() {
    super();
    const root = this.attachShadow({ mode: "open" });
    root.innerHTML = cardStyles + `
      <style>
        button { display: grid; justify-items: center; width: 100%; min-height: 131px; box-sizing: border-box; padding: 9px 7px 8px; align-content: center; border-radius: var(--ha-card-border-radius, 12px); }
        svg { display: block; width: 100px; max-width: 100%; height: auto; overflow: visible; margin-bottom: -5px; }
        .segments, .track { fill: none; stroke-width: 4; }
        .track { stroke: var(--divider-color); }
        .segments { opacity: .72; }
        .needle { color: color-mix(in srgb, var(--primary-text-color) 84%, var(--primary-color)); }
        .needle line { stroke: currentColor; stroke-width: 1.7; stroke-linecap: round; }
        .needle circle { fill: currentColor; }
        .value { font-size: 17px; line-height: 21px; font-weight: 600; font-variant-numeric: tabular-nums; }
        .label { line-height: 17px; text-align: center; }
      </style>
      <ha-card>
        <button type="button">
          <svg viewBox="0 0 100 68" aria-hidden="true">
            <path class="track"></path>
            <g class="segments"></g>
            <g class="needle"><line x1="50" y1="45"></line><circle cx="50" cy="45" r="2.8"></circle></g>
          </svg>
          <span class="value">—</span>
          <span class="label"></span>
        </button>
      </ha-card>
    `;
    this.button = root.querySelector("button");
    this.value = root.querySelector(".value");
    this.label = root.querySelector(".label");
    this.needle = root.querySelector(".needle");
    this.line = root.querySelector("line");
    this.segments = root.querySelector(".segments");
    root.querySelector(".track").setAttribute("d", gaugeArc(0, 100));
    this.button.addEventListener("click", () => openDetails(this, this.config.entity));
  }

  setConfig(config) {
    if (!config.entity) throw new Error("Configure a tank sensor.");
    this.config = config;
    const thresholds = Object.entries(config.severity ?? {}).sort(([, a], [, b]) => a - b);
    this.segments.replaceChildren(...thresholds.map(([color, start], index) => {
      const path = document.createElementNS("http://www.w3.org/2000/svg", "path");
      path.setAttribute("d", gaugeArc(start, thresholds[index + 1]?.[1] ?? 100));
      path.setAttribute("stroke", gaugeColors[color]);
      return path;
    }));
    this.render();
  }

  set hass(hass) {
    this.currentHass = hass;
    this.render();
  }

  render() {
    if (!this.config) return;
    const entity = this.currentHass?.states[this.config.entity];
    const raw = entity?.state;
    const level = typeof raw === "string" && raw.trim() !== "" ? Number(raw) : NaN;
    const valid = Number.isFinite(level);
    const format = this.currentHass?.formatEntityState;
    const reading = valid ? (format?.(entity) ?? `${level}%`) : "—";
    const name = this.config.name ?? entity?.attributes?.friendly_name ?? this.config.entity;
    this.value.textContent = reading;
    this.label.textContent = name;
    this.button.setAttribute("aria-label", `${name}: ${valid ? reading : "Unavailable"}`);
    this.needle.style.display = valid ? "" : "none";
    this.segments.style.display = valid ? "" : "none";
    if (valid) {
      const [x, y] = gaugePoint(Math.min(100, Math.max(0, level)), 32);
      this.line.setAttribute("x2", x);
      this.line.setAttribute("y2", y);
    }
  }

  getCardSize() { return 3; }
}

customElements.define("mooterhome-coach-status-card", MooterhomeCoachStatusCard);
customElements.define("mooterhome-door-card", MooterhomeDoorCard);
customElements.define("mooterhome-tank-gauge-card", MooterhomeTankGaugeCard);
