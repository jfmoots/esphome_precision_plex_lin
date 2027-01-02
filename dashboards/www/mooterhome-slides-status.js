const floorPlan = `  <defs>
    <path id="coach-34m5-footprint" d="M23 216H738C782 256 782 337 741 379H23Z"/>
  </defs>
  <g fill="none" stroke="currentColor" stroke-width="4" stroke-linecap="round" stroke-linejoin="round">
    <use href="#coach-34m5-footprint" fill="var(--plan-fill)"/>
    <!-- Panoramic windshield and mirrors -->
    <path d="M727 217C767 259 767 336 730 378M721 219C749 261 749 335 724 376" stroke-width="2.5"/>
    <path d="M705 217l-6-8m6 170-6 8" stroke-width="2.7"/>
    <rect x="687" y="197" width="18" height="12" rx="4" transform="rotate(-12 696 203)"/>
    <rect x="687" y="387" width="18" height="12" rx="4" transform="rotate(12 696 393)"/>
  </g>
  <g fill="none" stroke="currentColor" stroke-width="2.25" stroke-linecap="round" stroke-linejoin="round" opacity=".54">
    <!-- Rear closets and mid-coach bath -->
    <path d="M242 217v49h77v-49m-66 11h55v27h-55zM258 378v-53h62l22 13v40"/>
    <path d="M274 367v-11a8 8 0 0 1 16 0v11z"/>
    <!-- Entry and captain's chairs -->
    <path d="M559 378v-29h43v29m-34-20h25m-25 10h25"/>
    <rect x="608" y="239" width="58" height="42" rx="10"/>
    <rect x="608" y="314" width="58" height="42" rx="10"/>
    <path d="M620 243v34m0 41v34"/>
    <circle cx="682" cy="251" r="9"/>
    <path d="M28 225h61v44H28m0 58h54v43H28M374 377v-43h176v43m-108-42v42"/>
  </g>`;

const sections = {
  wardrobe: { label: "Wardrobe Slide", left: 83, right: 230, wall: 216, travel: -33, leader: 161.1 },
  sofa: { label: "Sofa Slide", left: 335, right: 619, wall: 216, travel: -54, leader: 478.9 },
  bedroom: { label: "Bedroom Slide", left: 72, right: 234, wall: 379, travel: 54, leader: 161.1 },
  awning: { label: "Patio Awning", left: 245, right: 635, wall: 379, travel: 58, leader: 478.9 },
};

const style = `
  :host { display: block; }
  ha-card {
    padding: 15px clamp(8px, 2vw, 20px) 16px;
    color: var(--primary-text-color);
    --plan-line: var(--mooter-coach-line, #67889f);
    --plan-fill: color-mix(in srgb, var(--plan-line) 9%, transparent);
    --position-in: var(--secondary-text-color);
    --position-out: var(--primary-color, #3e7ba9);
    --position-moving: var(--warning-color, #b77728);
    --position-unknown: var(--disabled-text-color, #858585);
  }
  h2 {
    margin: 0 0 14px 3px;
    font: inherit;
    font-size: 20px;
    line-height: 1.3;
  }
  .plan { max-width: 566px; margin-inline: auto; }
  svg { display: block; width: 100%; height: auto; color: var(--plan-line); }
  .callouts { display: grid; grid-template-columns: 39% 43%; text-align: center; }
  .callouts:first-child { margin-bottom: 4px; }
  .callouts:last-child { margin-top: 4px; }
  .callout { display: grid; justify-items: center; gap: 3px; font-size: 12px; font-weight: 600; }
  .callout, .part { --state-color: var(--position-unknown); }
  [data-state="in"] { --state-color: var(--position-in); }
  [data-state="out"], [data-state="partway"] { --state-color: var(--position-out); }
  [data-state="moving"] { --state-color: var(--position-moving); }
  .status {
    color: color-mix(in srgb, var(--state-color) 72%, var(--primary-text-color));
    background: color-mix(in srgb, var(--state-color) 15%, transparent);
    padding: 2px 8px;
    border-radius: 999px;
    font-size: 11px;
    line-height: 1.4;
    white-space: nowrap;
  }
  .panel, .leader, .arrow { stroke: var(--state-color); stroke-width: 2.5; }
  .panel { fill: color-mix(in srgb, var(--state-color) 18%, var(--card-background-color)); }
  .leader, .arrow { fill: none; stroke-linecap: round; stroke-linejoin: round; }
  [data-state="in"] .panel { stroke-width: 5; }
  [data-state="moving"] .panel, [data-state="unknown"] .panel { stroke-dasharray: 7 5; }
`;

function displayState(cover, inSignal, outSignal) {
  const state = cover?.state;
  const movingIn = inSignal?.state === "on" || state === "closing";
  const movingOut = outSignal?.state === "on" || state === "opening";
  const reportedPosition = cover?.attributes?.current_position ?? cover?.attributes?.estimated_position;
  const position = Number.isFinite(reportedPosition)
    ? Math.max(0, Math.min(100, reportedPosition)) / 100
    : null;

  if (movingIn || movingOut) {
    const direction = movingIn === movingOut ? null : movingIn ? "in" : "out";
    const label = direction ? `Moving ${direction}` : "Moving";
    return { status: "moving", label, extension: position ?? 0.5, direction };
  }
  if (cover?.attributes?.awning_close_unconfirmed === true) {
    return { status: "unknown", label: "Close unconfirmed", extension: position ?? 0 };
  }
  if (state !== "open" && state !== "closed") {
    return { status: "unknown", label: "Unavailable", extension: 0 };
  }
  if (state === "closed" || position === 0) return { status: "in", label: "In", extension: 0 };
  if (position === 1) return { status: "out", label: "Out", extension: 1 };
  if (position === null) return { status: "unknown", label: "Position unknown", extension: 0 };
  return { status: "partway", label: `Partway · ${Math.round(position * 100)}%`, extension: position };
}

function callout(key) {
  return `<div class="callout" data-callout="${key}" data-state="unknown">
    <span>${sections[key].label}</span><span class="status">Unavailable</span>
  </div>`;
}

function artworkParts(keys) {
  return keys.map((key) => `<g class="part" data-part="${key}" data-state="unknown">
    <path class="panel"/><path class="leader"/><path class="arrow"/>
  </g>`).join("");
}

function pathForPanel(key, section, edge) {
  const { left, right, wall } = section;
  if (wall === edge) return `M${left} ${wall}H${right}`;
  const taper = key === "awning" ? Math.abs(edge - wall) / 7 : 0;
  return `M${left} ${wall}L${left + taper} ${edge}H${right - taper}L${right} ${wall}Z`;
}

function motionArrow(section, edge, direction) {
  if (!direction) return "";
  const top = section.travel < 0;
  const x = section.leader + (section.leader < 200 ? 36 : 40);
  const outerY = edge + (top ? -1 : 1) * 21;
  const innerY = edge + (top ? -1 : 1) * 5;
  const [tail, tip] = direction === "in" ? [outerY, innerY] : [innerY, outerY];
  const barb = tip + Math.sign(tail - tip) * 5;
  return `M${x} ${tail}V${tip}m-5 ${barb - tip} 5 ${tip - barb} 5 ${barb - tip}`;
}

class MooterhomeSlidesStatusCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
  }

  setConfig(config) {
    for (const key of Object.keys(sections)) {
      for (const sensor of ["cover", "moving_in", "moving_out"]) {
        if (typeof config.entities?.[key]?.[sensor] !== "string") {
          throw new Error(`Configure entities.${key}.${sensor}.`);
        }
      }
    }

    this.config = config;
    const upper = ["wardrobe", "sofa"];
    const lower = ["bedroom", "awning"];
    this.shadowRoot.innerHTML = `<style>${style}</style><ha-card>
      <h2>Slides &amp; Awning</h2>
      <div class="plan">
        <div class="callouts">${upper.map(callout).join("")}</div>
        <svg viewBox="10 133 775 342" aria-hidden="true">
          ${floorPlan}
          ${artworkParts([...upper, ...lower])}
          <g fill="none" stroke="currentColor" stroke-width="2.25" stroke-linejoin="round" opacity=".54">
            <g data-furnishing="wardrobe"><path d="M97 191h119v17H97Zm58 0v17"/></g>
            <g data-furnishing="sofa">
              <rect x="352" y="176" width="44" height="31" rx="5"/>
              <rect x="402" y="176" width="44" height="31" rx="5"/>
              <path d="M358 182h32m18 0h32"/>
              <rect x="478" y="178" width="53" height="28" rx="6"/>
              <path d="M465 176v32m79-32v32m26-33h34v34h-34z"/>
            </g>
            <g data-furnishing="bedroom">
              <rect x="99" y="315" width="108" height="113" rx="9"/>
              <rect x="109" y="397" width="40" height="23" rx="5"/>
              <rect x="157" y="397" width="40" height="23" rx="5"/>
              <path d="M100 387h105"/>
            </g>
          </g>
        </svg>
        <div class="callouts">${lower.map(callout).join("")}</div>
      </div>
    </ha-card>`;
    this.parts = new Map();
    for (const key of Object.keys(sections)) {
      const part = this.shadowRoot.querySelector(`[data-part="${key}"]`);
      const calloutElement = this.shadowRoot.querySelector(`[data-callout="${key}"]`);
      this.parts.set(key, {
        part,
        calloutElement,
        status: calloutElement.querySelector(".status"),
        panel: part.querySelector(".panel"),
        leader: part.querySelector(".leader"),
        arrow: part.querySelector(".arrow"),
        furnishing: this.shadowRoot.querySelector(`[data-furnishing="${key}"]`),
        previous: null,
      });
    }
    this.update(this.currentHass?.states ?? {});
  }

  set hass(hass) {
    this.currentHass = hass;
    if (this.config) this.update(hass.states);
  }

  update(states) {
    for (const [key, section] of Object.entries(sections)) {
      const elements = this.parts.get(key);
      const ids = this.config.entities[key];
      const result = displayState(states[ids.cover], states[ids.moving_in], states[ids.moving_out]);
      const old = elements.previous;
      if (old && old.label === result.label && old.extension === result.extension && old.direction === result.direction) continue;
      elements.previous = result;

      const edge = section.wall + section.travel * result.extension;
      const upper = section.travel < 0;
      const leaderStart = upper ? 135 : 473;
      const leaderEnd = edge + (upper ? -3 : 3);
      elements.part.dataset.state = elements.calloutElement.dataset.state = result.status;
      elements.status.textContent = result.label;
      elements.panel.setAttribute("d", pathForPanel(key, section, edge));
      elements.leader.setAttribute("d", `M${section.leader} ${leaderStart}V${leaderEnd}`);
      elements.arrow.setAttribute("d", motionArrow(section, edge, result.direction));
      elements.furnishing?.setAttribute("transform", `translate(0 ${section.travel * (result.extension - 1)})`);
    }
  }

  getCardSize() { return 5; }

  getGridOptions() { return { columns: 12, rows: "auto", min_columns: 8 }; }
}

if (!customElements.get("mooterhome-slides-status-card")) {
  customElements.define("mooterhome-slides-status-card", MooterhomeSlidesStatusCard);
}

const diagnosticsStyle = `
  :host { display: block; }
  ha-card { color: var(--primary-text-color); }
  summary {
    display: flex;
    align-items: center;
    gap: 9px;
    min-height: 44px;
    box-sizing: border-box;
    padding: 10px 14px;
    list-style: none;
    cursor: pointer;
  }
  summary::-webkit-details-marker { display: none; }
  summary:focus-visible { outline: 2px solid var(--primary-color); outline-offset: -3px; border-radius: 10px; }
  .summary-copy { display: flex; flex: 1; flex-wrap: wrap; align-items: baseline; gap: 2px 8px; }
  .subtitle, thead, .method { color: var(--secondary-text-color); }
  .subtitle, thead { font-size: 11px; }
  summary ha-icon { --mdc-icon-size: 19px; color: var(--secondary-text-color); }
  details[open] summary ha-icon { transform: rotate(180deg); }
  .data { padding: 0 12px 9px; }
  table { width: 100%; border-collapse: collapse; table-layout: fixed; font-size: 12px; }
  col.signal { width: 15%; }
  th, td { padding: 6px 4px; border-top: 1px solid var(--divider-color); text-align: start; overflow-wrap: anywhere; }
  th { font-weight: 500; }
  button {
    appearance: none;
    padding: 0;
    border: 0;
    border-radius: 2px;
    background: transparent;
    color: inherit;
    font: inherit;
    text-align: start;
    overflow-wrap: anywhere;
    cursor: pointer;
  }
  button:focus-visible { outline: 2px solid var(--primary-color); outline-offset: 2px; }
  button[data-on] { color: var(--warning-color, #b36a16); font-weight: 600; }
  .method { margin: 6px 4px 3px; font-size: 12px; }
  @container (max-width: 350px) { th, td { padding-inline: 3px; } }
  :host { container-type: inline-size; }
`;

const diagnosticOrder = ["awning", "bedroom", "wardrobe", "sofa"];

function movementLabel(state) {
  if (state === "on") return "On";
  if (state === "off") return "Off";
  return "Unavailable";
}

function diagnosticCell(key, field) {
  return `<td><button type="button" data-section="${key}" data-field="${field}">Unavailable</button></td>`;
}

function diagnosticsMarkup() {
  const rows = diagnosticOrder.map((key) => `
    <tr>
      <th scope="row">${sections[key].label}</th>
      ${diagnosticCell(key, "moving_in")}
      ${diagnosticCell(key, "moving_out")}
      ${key === "awning" ? "<td>—</td>" : diagnosticCell(key, "cover")}
    </tr>`);
  return `<style>${diagnosticsStyle}</style><ha-card><details>
    <summary>
      <span class="summary-copy"><strong>Diagnostics</strong><span class="subtitle">Movement signals and position sources</span></span>
      <ha-icon icon="mdi:chevron-down" aria-hidden="true"></ha-icon>
    </summary>
    <div class="data">
      <table aria-label="Slide and awning diagnostics">
        <colgroup><col/><col class="signal"/><col class="signal"/><col/></colgroup>
        <thead><tr><th scope="col">Item</th><th scope="col">In signal</th><th scope="col">Out signal</th><th scope="col">Position source</th></tr></thead>
        <tbody>${rows.join("")}</tbody>
      </table>
      <p class="method">Awning control method · <button type="button" data-field="awning_method">Unavailable</button></p>
    </div>
  </details></ha-card>`;
}

const diagnosticNames = {
  moving_in: "In signal",
  moving_out: "Out signal",
  cover: "Position source",
};

class MooterhomeSlidesDiagnosticsCard extends HTMLElement {
  constructor() {
    super();
    this.attachShadow({ mode: "open" });
    this.shadowRoot.innerHTML = diagnosticsMarkup();
    this.readings = Array.from(this.shadowRoot.querySelectorAll("[data-field]"), (button) => ({
      button,
      section: button.dataset.section,
      field: button.dataset.field,
    }));
    this.shadowRoot.addEventListener("click", (event) => {
      const button = event.target.closest("button[data-field]");
      if (!button || !this.config) return;
      this.dispatchEvent(new CustomEvent("hass-more-info", {
        detail: { entityId: this.entityFor(button.dataset.section, button.dataset.field) },
        bubbles: true,
        composed: true,
      }));
    });
  }

  entityFor(section, field) {
    return field === "awning_method" ? this.config.awning_method : this.config.entities?.[section]?.[field];
  }

  setConfig(config) {
    this.config = config;
    for (const { section, field } of this.readings) {
      if (typeof this.entityFor(section, field) !== "string") throw new Error(`Configure the ${field} diagnostic sensor.`);
    }
    if (this.currentHass) this.renderStates();
  }

  set hass(hass) {
    this.currentHass = hass;
    if (this.config) this.renderStates();
  }

  renderStates() {
    for (const { button, section, field } of this.readings) {
      const entity = this.currentHass.states[this.entityFor(section, field)];
      let label;
      let reading;
      if (field === "awning_method") {
        label = "Awning control method";
        const state = entity?.state;
        reading = !state || state === "unknown" || state === "unavailable" ? "Unavailable" : state;
      } else {
        label = `${sections[section].label} ${diagnosticNames[field]}`;
        reading = field === "cover"
          ? entity?.attributes?.awning_close_unconfirmed === true
            ? "Close unconfirmed"
            : entity?.attributes?.position_source || "Unavailable"
          : movementLabel(entity?.state);
      }
      if (button.textContent !== reading) button.textContent = reading;
      button.toggleAttribute("data-on", field.startsWith("moving_") && entity?.state === "on");
      button.setAttribute("aria-label", `${label}: ${reading}`);
    }
  }

  getCardSize() { return 1; }
  getGridOptions() { return { columns: 12, rows: "auto", min_columns: 6 }; }
}

if (!customElements.get("mooterhome-slides-diagnostics-card")) {
  customElements.define("mooterhome-slides-diagnostics-card", MooterhomeSlidesDiagnosticsCard);
}
