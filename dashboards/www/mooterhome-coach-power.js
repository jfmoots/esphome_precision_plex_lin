const sources = {
  on: { label: "AC power", icon: "mdi:power-plug", style: "ac" },
  off: { label: "Battery power", icon: "mdi:battery", style: "battery" },
};
const alternatorSource = { label: "Alternator", icon: "mdi:engine", style: "alternator" };
const chargingVoltage = 13.8;
const unclearChargingSource = { label: "Charging source unclear", icon: "mdi:help-circle-outline", style: "unavailable" };
const unavailableSource = { label: "Source unavailable", icon: "mdi:power-plug-off-outline", style: "unavailable" };

const markup = `
  <style>
    :host { display: block; }
    ha-card {
      display: grid;
      gap: 15px;
      padding: 15px;
      color: var(--primary-text-color);
      container-type: inline-size;
    }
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
    button:focus-visible {
      outline: 2px solid var(--primary-color);
      outline-offset: 3px;
    }
    .source {
      --source-color: color-mix(in srgb, var(--primary-color) 75%, var(--primary-text-color));
      display: flex;
      align-items: center;
      gap: 11px;
      min-height: 74px;
      width: 100%;
      box-sizing: border-box;
      padding: 11px 12px;
      border-radius: 10px;
      color: var(--source-color);
      background: color-mix(in srgb, var(--source-color) 11%, var(--card-background-color));
    }
    .source[data-source="battery"] {
      --source-color: color-mix(in srgb, #658395 70%, var(--primary-text-color));
    }
    .source[data-source="unavailable"] { --source-color: var(--secondary-text-color); }
    .source[hidden] { display: none; }
    .converter-detail { font-size: 12px; color: var(--secondary-text-color); }
    .source-icon {
      display: grid;
      place-items: center;
      flex: 0 0 38px;
      width: 38px;
      height: 38px;
      border-radius: 50%;
      background: color-mix(in srgb, var(--source-color) 12%, transparent);
    }
    ha-icon { --mdc-icon-size: 21px; }
    .source-copy { display: grid; gap: 2px; }
    .label { font-size: 12px; color: var(--secondary-text-color); }
    .source-value { font-size: clamp(19px, 7cqi, 24px); font-weight: 600; line-height: 1.1; }
    .voltages { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); }
    .voltage {
      display: grid;
      gap: 2px;
      margin-inline: 9px 7px;
      border-radius: 3px;
    }
    .voltage + .voltage {
      padding-inline-start: 13px;
      margin-inline-start: 0;
      border-inline-start: 1px solid var(--divider-color);
      border-start-start-radius: 0;
      border-end-start-radius: 0;
    }
    .voltages[data-has-bus] { grid-template-columns: repeat(3, minmax(0, 1fr)); }
    .voltages[data-has-bus] .voltage { margin-inline: 3px 4px; }
    .voltages[data-has-bus] .voltage + .voltage { margin-inline-start: 0; padding-inline-start: 7px; }
    .voltages[data-has-bus] .reading { font-size: clamp(16px, 6.2cqi, 26px); }
    .voltage[hidden] { display: none; }
    @container (max-width: 220px) {
      .voltages[data-has-bus] { grid-template-columns: repeat(2, minmax(0, 1fr)); }
      .voltages[data-has-bus] .voltage[data-reading="bus"] {
        grid-column: 1 / -1;
        border-inline-start: 0;
        border-top: 1px solid var(--divider-color);
        margin: 8px 3px 0;
        padding: 8px 0 0;
      }
    }
    .reading {
      font-size: clamp(21px, 8cqi, 28px);
      font-weight: 600;
      letter-spacing: -.035em;
      line-height: 1.15;
      font-variant-numeric: tabular-nums;
      white-space: nowrap;
    }
    .unit { font-size: 12px; font-weight: 500; letter-spacing: 0; }
  </style>
  <ha-card>
    <button type="button" class="source" data-reading="ac" data-source="unavailable">
      <span class="source-icon" aria-hidden="true"><ha-icon icon="mdi:power-plug-off-outline"></ha-icon></span>
      <span class="source-copy">
        <span class="label">Power source</span>
        <span class="source-value">Source unavailable</span>
      </span>
    </button>
    <div class="voltages">
      <button type="button" class="voltage" data-reading="house">
        <span class="label">House battery</span>
        <span class="reading"><span class="value">—</span><span class="unit"></span></span>
      </button>
      <button type="button" class="voltage" data-reading="chassis">
        <span class="label">Chassis battery</span>
        <span class="reading"><span class="value">—</span><span class="unit"></span></span>
      </button>
      <button type="button" class="voltage" data-reading="bus" hidden>
        <span class="label">Bus voltage</span>
        <span class="reading"><span class="value">—</span><span class="unit"></span></span>
      </button>
    </div>
    <div class="source converter-status" data-source="unavailable" hidden>
      <span class="source-icon" aria-hidden="true"><ha-icon icon="mdi:flash-off"></ha-icon></span>
      <span class="source-copy">
        <span class="label">Converter status</span>
        <span class="source-value">Status unavailable</span>
        <span class="converter-detail"></span>
      </span>
    </div>
  </ha-card>
`;

function sourceFor(ac, engineRunning, chassisVoltage, busVoltage) {
  if (ac === "on") return sources.on;
  if (ac !== "off" || !Number.isFinite(busVoltage)) return unavailableSource;
  if (busVoltage < chargingVoltage) return sources.off;
  if (engineRunning && Number.isFinite(chassisVoltage) && chassisVoltage >= chargingVoltage) {
    return alternatorSource;
  }
  return unclearChargingSource;
}

function numberFromState(entity) {
  const raw = entity?.state;
  return typeof raw === "string" && raw.trim() !== "" ? Number(raw) : NaN;
}

function converterStatusFor(ac, bus) {
  if (ac === "off") {
    return { label: "Off", detail: "AC not detected", icon: "mdi:power-plug-off-outline", style: "battery" };
  }
  if (ac !== "on" || !Number.isFinite(bus)) {
    return { label: "Status unavailable", detail: "", icon: "mdi:flash-off", style: "unavailable" };
  }

  let label = "Mode unclear";
  let detail = "Estimated from bus voltage";
  if (bus >= 13.00 && bus <= 13.30) {
    label = "Storage";
    detail = "13.2 V target · Bus voltage estimate";
  } else if (bus >= 13.45 && bus <= 13.80) {
    label = "Normal";
    detail = "13.6 V target · Bus voltage estimate";
  } else if (bus >= 14.00 && bus <= 14.65) {
    label = "Boost or maintenance";
    detail = "14.4 V target · Bus voltage estimate";
  }
  return { label, detail, icon: "mdi:flash", style: "ac" };
}

function voltageFor(entity, language) {
  const voltage = numberFromState(entity);
  if (!Number.isFinite(voltage)) return { value: "—", unit: "", description: "Unavailable" };
  const value = new Intl.NumberFormat(language, {
    minimumFractionDigits: 2,
    maximumFractionDigits: 2,
  }).format(voltage);
  const unit = entity.attributes?.unit_of_measurement || "V";
  return { value, unit: ` ${unit}`, description: `${value} ${unit}` };
}

class MooterhomeCoachPowerCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.innerHTML = markup;
    this.source = this.shadowRoot.querySelector(".source");
    this.converter = this.shadowRoot.querySelector(".converter-status");
    this.converterIcon = this.converter.querySelector("ha-icon");
    this.converterLabel = this.converter.querySelector(".source-value");
    this.converterDetail = this.converter.querySelector(".converter-detail");
    this.sourceLabel = this.source.querySelector(".source-value");
    this.sourceIcon = this.source.querySelector("ha-icon");
    this.voltages = Array.from(this.shadowRoot.querySelectorAll(".voltage"), (button) => ({
      button,
      key: button.dataset.reading,
      label: button.querySelector(".label").textContent,
      value: button.querySelector(".value"),
      unit: button.querySelector(".unit"),
    }));
    this.shadowRoot.addEventListener("click", (event) => {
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
    for (const key of ["ac", "house", "chassis"]) {
      if (typeof config.entities?.[key] !== "string") throw new Error(`Configure entities.${key}.`);
    }
    for (const key of ["bus", "ignition", "engine_running"]) {
      if (config.entities[key] !== undefined && typeof config.entities[key] !== "string") {
        throw new Error(`Configure entities.${key} as an entity ID.`);
      }
    }
    this.entities = config.entities;
    this.converter.hidden = config.show_converter_status !== true;
    const hasBus = Boolean(this.entities.bus);
    this.shadowRoot.querySelector(".voltages").toggleAttribute("data-has-bus", hasBus);
    this.shadowRoot.querySelector('[data-reading="bus"]').hidden = !hasBus;
    this.previous = null;
    if (this.currentHass) this.renderStates();
  }

  set hass(hass) {
    this.currentHass = hass;
    if (this.entities) this.renderStates();
  }

  renderStates() {
    const hass = this.currentHass;
    const language = hass.locale?.language || "en";
    const ac = hass.states[this.entities.ac]?.state;
    const engineRunning = hass.states[this.entities.ignition]?.state === "on" &&
      hass.states[this.entities.engine_running]?.state === "on";
    const house = hass.states[this.entities.house];
    const chassis = hass.states[this.entities.chassis];
    const bus = hass.states[this.entities.bus];
    const inputs = [language, ac, engineRunning, house, chassis, bus];
    if (this.previous?.every((value, index) => value === inputs[index])) return;
    this.previous = inputs;

    const source = sourceFor(ac, engineRunning, numberFromState(chassis), numberFromState(bus));
    this.source.dataset.source = source.style;
    this.sourceLabel.textContent = source.label;
    this.sourceIcon.setAttribute("icon", source.icon);
    this.source.setAttribute("aria-label", `Power source: ${source.label}`);

    if (!this.converter.hidden) {
      const converter = converterStatusFor(ac, numberFromState(bus));
      this.converter.dataset.source = converter.style;
      this.converterIcon.setAttribute("icon", converter.icon);
      this.converterLabel.textContent = converter.label;
      this.converterDetail.textContent = converter.detail;
      this.converterDetail.hidden = !converter.detail;
    }

    const readings = { house, chassis, bus };
    for (const { button, key, label, value, unit } of this.voltages) {
      const reading = voltageFor(readings[key], language);
      value.textContent = reading.value;
      unit.textContent = reading.unit;
      button.setAttribute("aria-label", `${label}: ${reading.description}`);
    }
  }

  getCardSize() { return 3; }

  getGridOptions() { return { columns: 12, rows: "auto", min_columns: 8 }; }
}

if (!customElements.get("mooterhome-coach-power-card")) {
  customElements.define("mooterhome-coach-power-card", MooterhomeCoachPowerCard);
}

const powerDiagnosticsMarkup = `
  <style>
    :host { display: block; }
    summary {
      box-sizing: border-box;
      min-height: 54px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      padding: 8px 14px;
      cursor: pointer;
      list-style: none;
    }
    summary::-webkit-details-marker { display: none; }
    .title { display: block; font-weight: 500; }
    .subtitle { color: var(--secondary-text-color); font-size: 12px; }
    summary ha-icon { flex: none; color: var(--secondary-text-color); }
    details[open] summary ha-icon { transform: rotate(180deg); }
    .groups {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(min(100%, 205px), 1fr));
      gap: 12px 18px;
      padding: 10px 14px 12px;
      border-top: 1px solid var(--divider-color);
    }
    .groups.card-stack { grid-template-columns: minmax(0, 1fr); }
    h3 { margin: 0 0 4px; font-size: 14px; font-weight: 500; }
    dl, dd { margin: 0; }
    .reading {
      display: flex;
      flex-wrap: wrap;
      justify-content: space-between;
      gap: 4px 8px;
      padding: 5px 0;
    }
    .reading + .reading { border-top: 1px solid var(--divider-color); }
    dd { font-family: monospace; overflow-wrap: anywhere; }
  </style>
  <ha-card>
    <details>
      <summary>
        <span><span class="title">Diagnostics</span><span class="subtitle"></span></span>
        <ha-icon icon="mdi:chevron-down" aria-hidden="true"></ha-icon>
      </summary>
      <div class="groups"></div>
    </details>
  </ha-card>
`;

class MooterhomePowerDiagnosticsCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.innerHTML = powerDiagnosticsMarkup;
    this.groups = this.shadowRoot.querySelector(".groups");
    this.cards = [];
  }

  setConfig({ groups, cards, title, subtitle }) {
    const hasCards = Array.isArray(cards) && cards.length > 0;
    if (!hasCards && (!Array.isArray(groups) || groups.length === 0)) {
      throw new Error("Configure diagnostic groups or cards.");
    }
    this.shadowRoot.querySelector(".title").textContent = title ?? "Diagnostics";
    this.shadowRoot.querySelector(".subtitle").textContent = subtitle ?? "Raw sensor readings";
    this.readings = [];
    this.cards = [];
    this.cardRequest = null;
    this.groups.classList.toggle("card-stack", hasCards);
    if (hasCards) {
      this.groups.replaceChildren();
      this.mountCards(cards);
      return;
    }
    this.groups.replaceChildren(...groups.map(({ title, readings }) => {
      const group = document.createElement("section");
      const heading = document.createElement("h3");
      heading.textContent = title;
      const list = document.createElement("dl");
      for (const [label, entityId] of Object.entries(readings)) {
        const row = document.createElement("div");
        row.className = "reading";
        const term = document.createElement("dt");
        term.textContent = label;
        const value = document.createElement("dd");
        value.textContent = "Unavailable";
        row.append(term, value);
        list.append(row);
        this.readings.push({ entityId, value });
      }
      group.append(heading, list);
      return group;
    }));
    if (this.currentHass) this.renderStates();
  }

  set hass(hass) {
    this.currentHass = hass;
    for (const card of this.cards) card.hass = hass;
    if (this.readings) this.renderStates();
  }

  async mountCards(configs) {
    const request = {};
    this.cardRequest = request;
    try {
      const helpers = await window.loadCardHelpers();
      if (this.cardRequest !== request) return;
      this.cards = configs.map(config => helpers.createCardElement(config));
      if (this.currentHass) {
        for (const card of this.cards) card.hass = this.currentHass;
      }
      this.groups.replaceChildren(...this.cards);
    } catch {
      if (this.cardRequest === request) this.groups.textContent = "Diagnostic cards could not load.";
    }
  }

  renderStates() {
    for (const { entityId, value } of this.readings) {
      const entity = this.currentHass.states[entityId];
      const state = entity?.state ?? "Unavailable";
      const unit = state === "unavailable" || state === "unknown" ? undefined : entity?.attributes?.unit_of_measurement;
      const reading = unit ? `${state} ${unit}` : state;
      if (value.textContent !== reading) value.textContent = reading;
    }
  }

  getCardSize() { return 1; }
}

if (!customElements.get("mooterhome-power-diagnostics-card")) {
  customElements.define("mooterhome-power-diagnostics-card", MooterhomePowerDiagnosticsCard);
}
