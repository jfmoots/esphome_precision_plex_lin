# Changelog

Latest published firmware: **v0.6.20 receiver / build 022.0, v0.6.18 injector / build 020.0**. Use the [current guide](README.md) and [documentation index](docs/README.md) for present behavior. Entries below describe each release at the time; later versions supersede earlier limits.

The Workbench's v0.6.11-rc3 captures are research-branch evidence, not a published release. See [research status](docs/research_status.md).

## ESPHome Precision Plex LIN v0.6.20 - Receiver restart and OTA continuity

The PMM receiver now provides a **Restart Receiver** button. Before a native OTA upload blocks CAN processing, it captures the last valid stationary interval and completed travel checkpoint for each slide. Only a successful update and orderly shutdown can use the snapshot. The existing 15-second clock allowance includes upload time. Slow transfers, missing idle evidence or controller resets can still return the position source to `time`.

The receiver now checks stored diagnostics every 120 seconds so the records normally remain within HA's 150-second freshness limit. These reads do not clear codes. Use Precision Plex v5.5.39, keep HA and the injector online and idle for at least 20 seconds before rebooting, and wait for live telemetry to return. Verify positions after reconnecting. Check the physical endpoints before any manual calibration.

Set the receiver package references and `plex_ref` to `v0.6.20` in ESPHome Builder. Install only on the PMM receiver. The receiver reports build 022.0. Keep the injector at v0.6.18 build 020.0.

## ESPHome Precision Plex LIN v0.6.19 - Receiver travel checkpoints

Install Precision Plex v5.5.39 via Marketplace and restart HA. Use the PMM receiver package `esphome/examples/pmm-can-ack.yaml` from v0.6.19 and set `plex_ref: v0.6.19` in the device YAML. Keep the v0.6.18 injector. The receiver reports build 021.0. The injector build and motion timings are unchanged.

Visually confirm the bedroom, wardrobe or sofa slide is fully in or fully out. With CAN online and stationary, no active faults, a clear output latch and idle LIN requests, press the corresponding **Reset Fully Retracted** or **Reset Fully Extended** button. This assigns 0% or 100% without operating the motor or changing learned times. Stored faults may remain. An incorrect selection gives HA an incorrect position. CAN does not measure absolute position.

The position source shows `can_calibrated` for a manually confirmed endpoint. A qualifying observed full trip can establish `can_inferred`. HA checks both live and restored positions. The receiver identifies each continuous stationary interval independently per controller and saves continuity information on orderly shutdown. HA saves the selected endpoint. Keep HA and the injector online and idle for at least 20 seconds before a receiver restart. Recovery requires a matching controller clock and uninterrupted idle LIN evidence across the gap. Lost evidence or a hard power cut can return the source to `time`. Verify the physical endpoint again before recalibrating. Older receivers retain timed resets.

## ESPHome Precision Plex LIN v0.6.18 - Slide lease and Workbench

Build 020.0 extends the three slide leases from 800 to 1,200 ms and rejects expired renewals. The awning stays at 800 ms. Workbench shows the lease used for each slide run. Loss of communication can leave a slide commanded for up to 400 ms longer. CAN endpoint release and emergency runtime limits are unchanged. Install v5.5.38 via Marketplace and restart HA before flashing the injector from v0.6.18. Keep the existing v0.6.16 PMM receiver. Supervise movement with the factory stop ready.

## ESPHome Precision Plex LIN v0.6.17 - Consistent slide startup

Build 019.0 applies the bedroom six-request LIN startup to all three slides. Stop, lease and safety checks remain active. The awning keeps a single start. Install Precision Plex v5.5.33 first and update only the injector from this tag on existing v0.6.16 split installations. Supervise movement and keep factory controls available. Tested in simulation, pending physical testing.

## v0.6.16 - CAN-guided slide travel and injector diagnostics

Build 018.0 adds CAN-guided full slide requests and post-release injector startup diagnostics. Inspect start-to-PID32 delay, acknowledgement margin, hold count, timeout history and the last issue for each slide. The PMM receiver remains LIN receive-only. No fault clearing or controller setting changes.

Use [Precision Plex v5.5.32](https://github.com/jfmoots/Precision_Plex/releases/tag/v5.5.32) with both ESPs. Review the [setup and safeguards](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/docs/can-full.md) before operating. Build from source with your own credentials. Supervise movement and keep the factory controls available.

[Full Workbench](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/dashboards/lin_workbench.yaml) · [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/dashboards/sofa-diagnostics-view.yaml)

## v0.6.15 - Slide travel telemetry and Workbench

Build 017.2 adds one CAN Travel sensor for each of the sofa, wardrobe and bedroom slides. It reports drive timing, direction, interruptions and fault indicators through a short post-stop check. Observation only. No motion commands, changes to timers or controller writes.

Build the [combined ACK receiver](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.15/docs/pmm-receiver.md#7-install-the-combined-firmware) with your own secrets and controller addresses. Install [Precision Plex v5.5.31](https://github.com/jfmoots/Precision_Plex/releases/tag/v5.5.31) and update the [Precision Plex Workbench](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.15/dashboards/lin_workbench.yaml) or the [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.15/dashboards/sofa-diagnostics-view.yaml). Adapt entity IDs to your installation. The wireless TP injector needs no update. Distributed as source.

## v0.6.14 - Slide controller health

Build 017.1 adds 12 read-only diagnostics per slide to the combined PMM receiver, for 36 new entities across the sofa, wardrobe and bedroom.

- See the output fault latch and forward and reverse permissions from CAN broadcasts.
- Monitor controller uptime, regulator voltage, transmit and receive overflows, firmware build time and PCB identifier.
- Inspect motion, ignition and parking brake settings as raw codes. They do not indicate current vehicle conditions.

The [full Workbench](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.14/dashboards/lin_workbench.yaml) now includes Slides. Existing dashboards can replace just the [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.14/dashboards/sofa-diagnostics-view.yaml). Keep your own entity IDs and MAC labels.

Build the [ACK receiver package](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.14/docs/pmm-receiver.md#7-install-the-combined-firmware) with your own ESPHome secrets. Allow about a minute of idle time for the first readings. No integration or injector update is required. No slide movement, fault clearing or controller setting writes were added.

The development build received all nine additional PID replies from each of three Lippert 697096 controllers. A [bedroom extension capture](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.14/docs/lippert-capture.md#bedroom-extension-with-simultaneous-lin-and-can-capture) shows continued LIN holds after CAN drive stopped. Timing and movement controls are unchanged. The release is distributed as source.

## v0.6.13 - Lippert CAN slide diagnostics

Build 017.0 adds optional Lippert 697096 diagnostics to the dedicated SK Pang PMM receiver. The LIN-only receiver and wireless touchpad injector remain separate configurations.

- Track the sofa, wardrobe and bedroom by CAN MAC as addresses change. Each slide exposes drive state, last observed drive interval, supply voltage, CAN address, fault flags, stored records and record age.
- Read fault history while idle. No fault-clear operation, slide movement command or parameter write is included in the CAN component.
- Compare HA requests, LIN signals and CAN drive feedback in the Precision Plex Workbench Slides view.
- Follow the illustrated wiring tables for J5, straight-through jumpers, two 120 Ω ends and the unpowered resistance check.

**Installation** — Use the [hardware guide and ESPHome package](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.13/docs/pmm-receiver.md) with your own credentials and controller MACs. Start with silent capture to identify the bus. The ACK profile is for a verified 250 kbit/s bus with diagnostic source 0xA0 free. It acknowledges frames and makes diagnostic requests. The existing LIN-only configuration does not enable CAN automatically. No HA integration or injector update is required.

**Limits** — Stopped output does not establish a travel limit. The tested controllers did not broadcast absolute position or motor current. The sofa rejected all seven candidate motor PID reads. Only the sofa direction mapping was physically verified. Review the [field notes](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.13/docs/lippert-capture.md) and [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.13/dashboards/sofa-diagnostics-view.yaml).

**Validation** — Host tests passed. The GitHub-backed ACK package compiled for ESP32-S3 with ESPHome 2026.10.2. The development build read all three controllers in the coach. The tagged build has not been flashed to the coach. Build from source with your own ESPHome secrets.

## v0.6.12 - Dedicated PMM receiver

Build 016.0 adds a receive-only ESPHome configuration for the SK Pang ESP32S3-CAN-LIN Rev B. The receiver reports valid frames, Wi-Fi signal, uptime and IP address. It publishes decoded telemetry on a separate event and exposes no command actions.

Use [Precision Plex v5.5.29](https://github.com/jfmoots/Precision_Plex/releases/tag/v5.5.29) for split routing. Keep the existing wireless TP bridge for injection and command timing. The existing single-bridge configuration remains supported.

See the [wiring guide](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.12/docs/hardware.md#dedicated-pmm-receiver) before connecting. The [receiver example](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.12/esphome/examples/pmm-lin-rx.yaml) tracks receiver-stable. Set its external component ref to v0.6.12 for a pinned build. Compile with your own ESPHome secrets.

## v0.6.11 - Slide startup and hold diagnostics

Build 015.0 promotes the RC8 slide behavior. The bedroom sends six start requests beginning in the first eligible PID5E slot, with no extra settling delay. The first transmission starts the duration clock. Stop, lease expiry and safety checks remain active through startup. Other covers retain a single start.

The bridge logs hold timing, skipped slots, renewal gaps and PID32 command status. PID32 cannot verify physical travel. RC8 field captures included bedroom extension and retraction with no missed hold slots. Sofa and wardrobe were not physically retested for this release.

Use the v0.6.11 component and matching firmware version substitution together. Existing action names and snapshot schema are unchanged.

## v0.6.10 - Bridge BLE Pilot and HVAC Auxiliary Telemetry

- Publishes changes to each rotating PID9C/PIDDD value and PID37 operating state
  with timestamps from the same bridge clock. The auxiliary decoder is receive-only.
- Ships the BLE awning-light pilot with persistent GATT caching, bond and
  connection diagnostics, passive advertisement reuse and command disconnect.
- Keeps the existing Home Assistant snapshot schema and command action names.

## v0.6.9 - Telemetry Snapshot Filtering and Freshness Fix

- Uses the Arduino clock for both LIN frame timestamps and snapshot age
  calculations. On ESP32, a small offset between the Arduino and ESPHome
  clocks could wrap an unsigned age and briefly disable fresh LIN output and
  motion controls in Home Assistant.
- Preserves the existing freshness thresholds and Home Assistant event schema.
- Publishes an immediate telemetry snapshot for changes to decoded PID32, PID37, and PIDEC snapshot fields.
- Keeps raw frame changes in the existing analyzer and diagnostic logs.

## v0.6.8 - LIN Generator Control

- Adds PID5E commands for manual Start and Stop and managed AutoStart and AutoStop.
- Acknowledges generator commands with fresh PIDBA state and publishes the result to Home Assistant.
- Adds the native generator action to the example. Pairs with Precision Plex integration v5.5.19.

## v0.6.7 - Leased Slide Control

- Adds leased LIN motion for the bedroom, sofa, and wardrobe slides.
- Uses PID32 to confirm slide movement and release. A single bridge lease owns movement at a time.
- Adds native ESPHome actions for all three slides to the example configuration.

## v0.6.6 - Leased Patio Awning Control

- Recovers checksum-valid PID32 motion frames following an unanswered PID76 header.
- Adds leased patio-awning movement with PID32 start and stop feedback.
- Adds acknowledged PID5E desired-state control for the awning light, water heater, and water pump.

## v0.6.5 - Restart-Safe Snapshot Recovery

- Sends a complete snapshot on startup and at least every 30 seconds so a
  restarted Home Assistant instance can repopulate LIN-only readings without
  waiting for telemetry to change.
- Includes command-intent age in complete snapshots so consumers can reject a
  cached command during initial synchronization.
- Keeps compact two-second heartbeats between complete snapshots.

## v0.6.4 - Compact Heartbeat Snapshots

- Keeps the two-second snapshot heartbeat used for rapid bridge-failure
  detection and Bluetooth fallback.
- Sends only schema, version, sequence, uptime, bus health, source freshness,
  and capability fields when no decoded telemetry changed.
- Continues sending the complete snapshot immediately for every meaningful
  telemetry or command-intent change.
- Pairs with Precision Plex integration v5.5.8.

## v0.6.3 - Unified Command Intent Observer

- Added an edge-driven PID1F/PID5E command observer.
- Normalized toggle, motion-start, and motion-stop events into the snapshot.
- Deduplicated request/active phases, repeated holds, housekeeping, and local
  PID5E command echoes.
- Kept PID32 as authoritative output confirmation.
- Paired with Precision Plex integration v5.5.6.

## v0.6.2 - Complete Generator Runtime Telemetry

- Decodes the PIDBA whole-hour counter from data bytes 1-3 as little-endian
  packed BCD and combines it with the page low-nibble tenths digit.
- Rejects runtime frames containing any invalid BCD digit.
- Publishes `generator_runtime_tenths`, `generator_runtime_hours`, and an
  explicit validity flag in the LIN snapshot.
- Corrects the PID32 generator-running bit from data byte 5 to data byte 6.
- Records `125.4` as the Bluetooth-correlated result while retaining the
  `125.9 -> 126.0` rollover as final carry validation.

## v0.6.1 - Change-Driven Snapshot Delivery

- Emits a snapshot immediately when PID32 outputs, PIDBA coach telemetry,
  PIDEC flags, or either PID37 HVAC zone changes meaningfully.
- Uses a two-second unchanged heartbeat only to maintain freshness.
- Adds snapshot sequence and reason fields for transport diagnostics.
- Avoids treating repeated high-frequency LIN frames as telemetry changes.
- Pairs with Precision Plex integration v5.5.1.

## v0.6.0 - Integration-Owned Event Telemetry

- Adds a versioned `on_snapshot` component trigger and one-second freshness
  heartbeat for the Precision Plex integration.
- Moves decoded entity naming, availability, and transport policy out of the
  production ESPHome YAML and into Home Assistant.
- Includes PIDBA core telemetry, PID32 outputs/movement, PIDEC coach flags,
  and independently fresh PID37 HVAC zones in the snapshot contract.
- Reduces the production node from dozens of template entities to the LIN
  component plus its two hardware/research buttons.
- Retains Build 013.1 movement decodes and Bluetooth command ownership.

## v0.5.1 - External Component Compile Fix

- Makes every top-level decoder header safe for ESPHome's generated aggregate
  header and removes the recursive `esphome.h` include from protocol primitives.
- Replaces the broad recursive include with targeted logging and UART headers.
- Adds the required targeted UART component include.
- Renames the ESPHome wrapper namespace to avoid colliding with the legacy
  decoder namespace.
- Fixes LIN TX counter log formatting for current ESP32 toolchains.
- Leaves the Build 013.1 telemetry behavior and Home Assistant entity contract
  unchanged.

## v0.5.0 - GitHub External Component Baseline

- Converts the field-tested LIN Analyzer Build 013.1 into a versioned ESPHome
  external component.
- Preserves automatic LIN parsing, telemetry entities, freshness signals,
  flight recording, and the safe PID5E awning-light command test.
- Includes the corrected PID32 direction mappings for the bedroom slide and
  sofa extend.
- Adds a production example pinned to the `v0.5.0` GitHub release tag.
- Records the observed PID5E motor-command sequence while leaving motor control
  disabled pending stop/release captures.

The full legacy build history is retained in
[`docs/protocol/CHANGELOG.md`](docs/protocol/CHANGELOG.md).
