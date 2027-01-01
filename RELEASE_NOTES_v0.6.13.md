# ESPHome Precision Plex LIN v0.6.13 - Lippert CAN slide diagnostics

Build 017.0 adds optional Lippert 697096 diagnostics to the dedicated SK Pang PMM receiver. The LIN-only receiver and wireless touchpad injector remain separate configurations.

- Track the sofa, wardrobe and bedroom by CAN MAC as addresses change. Each slide exposes drive state, last observed drive interval, supply voltage, CAN address, fault flags, stored records and record age.
- Read fault history while idle. No fault-clear operation, slide movement command or parameter write is included in the CAN component.
- Compare HA requests, LIN signals and CAN drive feedback in the Precision Plex Workbench Slides view.
- Follow the illustrated wiring tables for J5, straight-through jumpers, two 120 Ω ends and the unpowered resistance check.

**Installation** — Use the [hardware guide and ESPHome package](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.13/docs/pmm-receiver.md) with your own credentials and controller MACs. Start with silent capture to identify the bus. The ACK profile is for a verified 250 kbit/s bus with diagnostic source 0xA0 free. It acknowledges frames and makes diagnostic requests. The existing LIN-only configuration does not enable CAN automatically. No HA integration or injector update is required.

**Limits** — Stopped output does not establish a travel limit. The tested controllers did not broadcast absolute position or motor current. The sofa rejected all seven candidate motor PID reads. Only the sofa direction mapping was physically verified. Review the [field notes](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.13/docs/lippert-capture.md) and [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.13/dashboards/sofa-diagnostics-view.yaml).

**Validation** — Host tests passed. The GitHub-backed ACK package compiled for ESP32-S3 with ESPHome 2026.10.2. The development build read all three controllers in the coach. The tagged build has not been flashed to the coach. Build from source with your own ESPHome secrets.
