# ESPHome Precision Plex LIN

ESPHome external component and reference firmware for an ESP32/LIN-transceiver bridge on the Precision Plex coach network. The reference installation is a Georgetown GT5 34M5.

The bridge publishes LIN snapshots and exposes supported native command actions. The companion [Precision Plex Home Assistant integration](https://github.com/jfmoots/Precision_Plex) creates the coach entities and selects LIN or Bluetooth transport.

## Current status

The PMM receiver now provides a **Restart Receiver** button. Before a native OTA upload blocks CAN processing, it captures the last valid stationary interval and completed travel checkpoint for each slide. Only a successful update and orderly shutdown can use the snapshot. The existing 15-second clock allowance includes upload time. Slow transfers, missing idle evidence or controller resets can still return the position source to `time`.

The receiver now checks stored diagnostics every 120 seconds so the records normally remain within HA's 150-second freshness limit. These reads do not clear codes. Use Precision Plex v5.5.39, keep HA and the injector online and idle for at least 20 seconds before rebooting, and wait for live telemetry to return. Verify positions after reconnecting. Check the physical endpoints before any manual calibration.

Set the receiver package references and `plex_ref` to `v0.6.20` in ESPHome Builder. Install only on the PMM receiver. The receiver reports build 022.0. Keep the injector at v0.6.18 build 020.0.

Visually confirm the bedroom, wardrobe or sofa slide is fully in or fully out. With CAN online and stationary, no active faults, a clear output latch and idle LIN requests, press the corresponding **Reset Fully Retracted** or **Reset Fully Extended** button. This assigns 0% or 100% without operating the motor or changing learned times. Stored faults may remain. An incorrect selection gives HA an incorrect position. CAN does not measure absolute position.

The position source shows `can_calibrated` for a manually confirmed endpoint. A qualifying observed full trip can establish `can_inferred`. HA checks both live and restored positions. The receiver identifies each continuous stationary interval independently per controller and saves continuity information on orderly shutdown. HA saves the selected endpoint. Keep HA and the injector online and idle for at least 20 seconds before a receiver restart. Recovery requires a matching controller clock and uninterrupted idle LIN evidence across the gap. Lost evidence or a hard power cut can return the source to `time`. Verify the physical endpoint again before recalibrating. Older receivers retain timed resets.

- LIN telemetry covers battery voltage, tanks, propane, generator state/runtime, output and motion bits, coach power flags, and both HVAC zones.
- Native LIN control supports the awning light, water pump, water heater, patio awning, Bedroom/Sofa/Wardrobe slides, and four generator actions.
- The optional BLE example includes an **awning-light pilot**, saved bonding, persistent GATT caching, passive advertisement reuse, and command disconnect.
- PID9C/PIDDD auxiliary telemetry and PID37 operating-state changes have timestamps from the same bridge clock. Auxiliary decoding is receive-only.

Build 019.0 adds [CAN-guided full travel and injector diagnostics](docs/can-full.md). Build 017.2 introduced [travel observation](docs/workbench.md#travel-learning). Build 017.1 adds [controller health and motor permissions](docs/lippert-capture.md#controller-health-on-the-slides-view) to the three-slide diagnostics introduced in 017.0. Build 016.0 added a dedicated PMM receiver for [split routing](docs/hardware.md#dedicated-pmm-receiver). Build 015.0 introduced the RC8 slide behavior. Each slide sends up to six start requests beginning in the first eligible PID5E slot, with no extra settling delay. The first transmission starts the duration clock. Stop, lease expiry and safety checks remain active through startup. The awning retains a single start.

The bridge logs hold timing, skipped slots, renewal gaps and PID32 command status. PID32 cannot verify physical travel. RC8 field captures included bedroom extension and retraction with no missed hold slots. Sofa and wardrobe were not physically retested for this release.

Use the v0.6.18 component and matching firmware version substitution together. Existing action names and snapshot schema are unchanged.

See [validation and research status](docs/research_status.md).

[PMM and CAN hardware guide](docs/pmm-receiver.md) · Pigtail, daisy chains, termination and setup

## Choose a configuration

| Configuration | Purpose |
| --- | --- |
| [Three-slide diagnostics](docs/pmm-receiver.md#7-install-the-combined-firmware) | PMM LIN receiver plus CAN diagnostics for the sofa, wardrobe and bedroom |
| [Silent survey](esphome/examples/pmm-can-capture.yaml) | Discover CAN identities |
| [PMM receiver](esphome/examples/pmm-lin-rx.yaml) | Receive-only telemetry with a separate wireless TP injector |
| [LIN-only example](esphome/examples/precision_plex_lin_analyzer.yaml) | LIN telemetry and native output, motion, and generator actions |
| [BLE-capable example](esphome/examples/precision_plex_lin_ble.yaml) | The same LIN functions plus the bridge BLE awning-light pilot |

The LIN-only example pins its external component to **v0.6.18**:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/jfmoots/esphome_precision_plex_lin
      ref: v0.6.18
      path: esphome/components
    components:
      - precision_plex_lin
    refresh: 0s
```

For the BLE example, check out the desired release and preserve its relative paths to `../components` and `awning_ble_test.h`. It loads local components rather than a Git tag.

Follow [installation](docs/installation.md) and [hardware](docs/hardware.md) before compiling or flashing. Use the example secrets file as a template for local credentials.

## Commands and confirmation

Native outputs use desired-state requests confirmed by PID32. Awning and slide commands use renewable leases, local coach-state checks, and PID32 movement/release feedback. Generator requests use PIDBA acceptance feedback; a managed AutoStart/AutoStop sequence can continue after acceptance.

Bluetooth fallback is appropriate only when LIN was unavailable before sending or explicitly reports `not_sent`. Ambiguous delivery or a safety refusal must not trigger an automatic duplicate command. See [command actions](docs/commands.md).

The bridge BLE pilot covers the awning light only. Current Home Assistant HVAC control uses the HA host's Bluetooth path and LIN PID37 confirmation; it is not a released bridge-native HVAC command feature.

## Known limits

- Generator runtime uses validated packed BCD and has matched Bluetooth; whole-hour rollover remains an open field check.
- The **120 V AC Present** flag can remain off while generator power is usable. It is not a proven universal AC-source detector.
- Tank-heater relay state is decoded, but the touchscreen owns its Enabled policy. There is no supported native desired-state tank-heater action.
- Auxiliary HVAC publishers and several field meanings remain open.
- Protocol mappings and hardware validation are coach-specific.

## Documentation

Start with the [documentation index](docs/README.md), [protocol index](docs/protocol/README.md), and [changelog](CHANGELOG.md).

The shipped [Workbench dashboard](dashboards/lin_workbench.yaml) is an installation-specific example. The [setup guide](docs/workbench.md#dashboard-example) lists the custom cards, theme and local references used by the live dashboard.

Keep factory controls and interlocks intact. Observe motion directly and verify the physical result after an unconfirmed stop.

For an independent PMM telemetry source see [dedicated receiver wiring and setup](docs/hardware.md#dedicated-pmm-receiver).
