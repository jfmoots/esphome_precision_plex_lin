const metrics = [
  ["phase", "HVAC Phase"],
  ["operating_state", "Operating State"],
  ["fan", "Fan State"],
  ["lockout", "Compressor Lockout"],
  ["countdown", "Lockout Countdown"],
];
const zones = [["front", "HVAC 1", "Front"], ["rear", "HVAC 2", "Rear"]];

const readableStates = new Map([
  ["idle_manual_or_no_request", "Idle"],
  ["off_idle", "Off / idle"],
  ["furnace_selected_idle", "Furnace idle"],
  ["furnace_call_ignition", "Furnace ignition requested"],
  ["furnace_heat_active", "Furnace heating"],
  ["furnace_satisfied_post_cycle", "Furnace cycle complete"],
  ["heat_pump_request_context", "Heat pump requested"],
  ["cooling_request_context", "Cooling requested"],
  ["controller_satisfied_or_waiting_candidate", "Possibly satisfied or waiting"],
  ["furnace_context", "Furnace selected"],
  ["fan_low_running", "Fan running (low)"],
  ["fan_high_running", "Fan running (high)"],
  ["cool_satisfied", "Cooling setpoint reached"],
  ["cooling_active_low", "Cooling (low)"],
  ["cooling_active_high", "Cooling (high)"],
  ["heat_selected_or_waiting", "Heating selected or waiting"],
  ["heat_pump_active_low", "Heat pump heating (low)"],
  ["heat_pump_active_high_candidate", "Heat pump may be heating (high)"],
]);

const styles = `
  :host { display: block; container-type: inline-size; }
  ha-card { color: var(--primary-text-color); }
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
  .diagnostics-title { display: block; font-weight: 500; }
  .diagnostics-subtitle { color: var(--secondary-text-color); font-size: 12px; }
  summary ha-icon { flex: none; color: var(--secondary-text-color); }
  details[open] summary ha-icon { transform: rotate(180deg); }
  .table-content { padding: 0 12px 8px; }
  table { width: 100%; table-layout: fixed; border-collapse: collapse; }
  col.description { width: 32%; }
  th, td { padding: 8px 5px; text-align: start; vertical-align: middle; }
  thead th { font-size: 13px; font-weight: 600; }
  tbody th { font-size: 12px; font-weight: 500; }
  tbody tr { border-top: 1px solid var(--divider-color); }
  .zone-name { display: block; font-size: 11px; font-weight: 400; color: var(--secondary-text-color); }
  .mobile-zone { display: none; }
  button {
    appearance: none;
    width: 100%;
    min-height: 28px;
    margin: 0;
    padding: 1px 0;
    border: 0;
    border-radius: 3px;
    background: transparent;
    color: inherit;
    font: inherit;
    font-size: 12px;
    line-height: 1.3;
    text-align: start;
    overflow-wrap: anywhere;
    cursor: pointer;
  }
  button:focus-visible { outline: 2px solid var(--primary-color); outline-offset: 2px; }
  @media (max-width: 650px) {
    table, tbody { display: block; }
    colgroup { display: none; }
    thead { position: absolute; width: 1px; height: 1px; overflow: hidden; clip-path: inset(50%); white-space: nowrap; }
    tbody tr { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); }
    tbody tr:first-child { border-top: 0; }
    tbody th { grid-column: 1 / -1; padding-bottom: 2px; font-size: 13px; }
    tbody td { padding-top: 0; }
    .mobile-zone { display: block; font-size: 11px; color: var(--secondary-text-color); }
  }
  @container (max-width: 325px) {
    th, td { padding-inline: 3px; }
  }
`;

function tableMarkup() {
  const headers = zones.map(([, name, zone]) =>
    `<th scope="col">${name}<span class="zone-name">${zone}</span></th>`);
  const rows = metrics.map(([key, label]) => {
    const cells = zones.map(([zone, name]) => `
      <td role="cell">
        <span class="mobile-zone" aria-hidden="true">${name}</span>
        <button type="button" data-zone="${zone}" data-metric="${key}" data-label="${name} ${label}">
          <span class="value">—</span>
        </button>
      </td>`);
    return `<tr role="row"><th scope="row" role="rowheader">${label}</th>${cells.join("")}</tr>`;
  });
  return `<ha-card><details>
    <summary>
      <span><span class="diagnostics-title">Diagnostics</span><span class="diagnostics-subtitle">Front and rear HVAC readings</span></span>
      <ha-icon icon="mdi:chevron-down" aria-hidden="true"></ha-icon>
    </summary>
    <div class="table-content">
      <table role="table" aria-label="HVAC diagnostics comparison">
    <colgroup><col class="description"/><col/><col/></colgroup>
    <thead role="rowgroup"><tr role="row"><th scope="col">Description</th>${headers.join("")}</tr></thead>
    <tbody role="rowgroup">${rows.join("")}</tbody>
      </table>
    </div>
  </details></ha-card>`;
}

class MooterhomeHvacDiagnosticsCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.innerHTML = `<style>${styles}</style>${tableMarkup()}`;
    this.readings = Array.from(this.shadowRoot.querySelectorAll("button"), (button) => ({
      button,
      value: button.querySelector(".value"),
      ...button.dataset,
    }));
    this.shadowRoot.addEventListener("click", (event) => {
      const button = event.target.closest("button[data-zone]");
      if (!button || !this.entities) return;
      const { zone, metric } = button.dataset;
      this.dispatchEvent(new CustomEvent("hass-more-info", {
        bubbles: true,
        composed: true,
        detail: { entityId: this.entities[zone][metric] },
      }));
    });
  }

  setConfig(config) {
    for (const { zone, metric } of this.readings) {
      if (typeof config.entities?.[zone]?.[metric] !== "string") throw new Error(`Configure entities.${zone}.${metric}.`);
    }
    this.entities = config.entities;
    this.previous = null;
    if (this.currentHass) this.renderStates();
  }

  set hass(hass) {
    this.currentHass = hass;
    if (this.entities) this.renderStates();
  }

  renderStates() {
    const hass = this.currentHass;
    const stateObjects = this.readings.map(({ zone, metric }) => hass.states[this.entities[zone][metric]]);
    const inputs = [hass.locale, ...stateObjects];
    if (this.previous?.every((state, index) => state === inputs[index])) return;
    this.previous = inputs;
    for (const [index, { button, value, label, metric }] of this.readings.entries()) {
      const entity = stateObjects[index];
      const formatted = entity ? hass.formatEntityState?.(entity) ?? entity.state : "Unavailable";
      const isHvacState = metric === "phase" || metric === "operating_state" || metric === "fan";
      let reading = formatted;
      if (entity && isHvacState) {
        reading = readableStates.get(entity.state) ?? formatted;
        if (reading === entity.state && /^[a-z0-9]+(?:_[a-z0-9]+)+$/.test(reading)) {
          reading = reading[0].toUpperCase() + reading.slice(1).replaceAll("_", " ");
        }
      }
      value.textContent = reading;
      button.setAttribute("aria-label", `${label}: ${reading}`);
    }
  }

  getCardSize() { return 6; }
}

if (!customElements.get("mooterhome-hvac-diagnostics-card")) {
  customElements.define("mooterhome-hvac-diagnostics-card", MooterhomeHvacDiagnosticsCard);
}

class MooterhomeFanRainProtection extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.innerHTML = `
      <style>
        :host { display: block; }
        .row {
          display: flex;
          align-items: center;
          justify-content: space-between;
          gap: 8px;
          box-sizing: border-box;
          min-height: var(--feature-height, 42px);
          padding-inline: 10px;
          border-radius: var(--feature-border-radius, 12px);
          background: var(--secondary-background-color);
          color: var(--primary-text-color);
        }
        .label { display: flex; align-items: center; gap: 8px; font-size: 13px; }
        ha-icon { --mdc-icon-size: 18px; color: var(--secondary-text-color); }
      </style>
      <div class="row">
        <span class="label"><ha-icon icon="mdi:weather-rainy" aria-hidden="true"></ha-icon>Rain Protection</span>
        <ha-entity-toggle></ha-entity-toggle>
      </div>
    `;
    this.toggle = this.shadowRoot.querySelector("ha-entity-toggle");
    customElements.whenDefined("ha-entity-toggle").then(() => this.syncState());
  }

  setConfig({ entity }) {
    if (typeof entity !== "string" || !entity.startsWith("switch.")) {
      throw new Error("Configure a rain protection switch entity.");
    }
    this.entityId = entity;
    this.syncState();
  }

  set hass(hass) {
    this.currentHass = hass;
    this.syncState();
  }

  syncState() {
    if (customElements.get("ha-entity-toggle")) {
      this.toggle.stateObj = this.currentHass?.states[this.entityId];
    }
  }
}

if (!customElements.get("mooterhome-fan-rain-protection")) {
  customElements.define("mooterhome-fan-rain-protection", MooterhomeFanRainProtection);
}

class MooterhomeFanGrid extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.innerHTML = `
      <style>
        :host { display: block; }
        h2 {
          margin: 0;
          padding: 14px 16px 6px;
          font-size: 20px;
          font-weight: 500;
          line-height: 1.25;
        }
        .fans { display: grid; grid-template-columns: minmax(0, 1fr); }
        .fans[data-wide] { grid-template-columns: repeat(3, minmax(0, 1fr)); }
        .fans > * {
          min-width: 0;
          --ha-card-background: transparent;
          --ha-card-border-width: 0px;
          --ha-card-box-shadow: none;
        }
        .fans:not([data-wide]) > * + * { border-block-start: 1px solid var(--divider-color); }
        .fans[data-wide] > * + * { border-inline-start: 1px solid var(--divider-color); }
      </style>
      <ha-card>
        <h2 id="fan-title">Roof Vent Fans</h2>
        <div class="fans" role="group" aria-labelledby="fan-title"></div>
      </ha-card>
    `;
    this.grid = this.shadowRoot.querySelector(".fans");
    this.cards = [];
    this.resizeObserver = new ResizeObserver(([entry]) => {
      this.grid.toggleAttribute("data-wide", entry.contentRect.width >= 551);
    });
  }

  connectedCallback() {
    this.resizeObserver.observe(this.grid);
  }

  disconnectedCallback() {
    this.resizeObserver.disconnect();
  }

  setConfig(config) {
    if (!Array.isArray(config.cards) || config.cards.length !== 3) {
      throw new Error("Configure three fan cards.");
    }
    this.config = config;
    this.loadCards(config).catch((error) => {
      if (this.config === config) this.grid.textContent = error.message;
    });
  }

  async loadCards(config) {
    const helpers = await window.loadCardHelpers();
    if (this.config !== config) return;
    this.cards = config.cards.map((card) => helpers.createCardElement(card));
    this.grid.replaceChildren(...this.cards);
    if (this.currentHass) this.hass = this.currentHass;
  }

  set hass(hass) {
    this.currentHass = hass;
    for (const card of this.cards) card.hass = hass;
  }

  getCardSize() { return 4; }
}

if (!customElements.get("mooterhome-fan-grid")) {
  customElements.define("mooterhome-fan-grid", MooterhomeFanGrid);
}
