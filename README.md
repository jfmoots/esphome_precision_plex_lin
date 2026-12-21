# ESPHome Precision Plex LIN

ESPHome external component and reference firmware for an ESP32/LIN-transceiver bridge on the Precision Plex coach network. The reference installation is a Georgetown GT5 34M5.

The bridge publishes LIN snapshots and exposes supported native command actions. The companion [Precision Plex Home Assistant integration](https://github.com/jfmoots/Precision_Plex) creates the coach entities and selects LIN or Bluetooth transport.

## Current status

The latest published release is **v0.6.10**, build **014.3**, matching the component's version header.

- LIN telemetry covers battery voltage, tanks, propane, generator state/runtime, output and motion bits, coach power flags, and both HVAC zones.
- Native LIN control supports the awning light, water pump, water heater, patio awning, Bedroom/Sofa/Wardrobe slides, and four generator actions.
- The optional BLE example includes an **awning-light pilot**, saved bonding, persistent GATT caching, passive advertisement reuse, and command disconnect.
- PID9C/PIDDD auxiliary telemetry and PID37 operating-state changes have timestamps from the same bridge clock. Auxiliary decoding is receive-only.

The LIN Workbench contains later observations and **v0.6.11-rc3 research captures**. That firmware is on a research branch, not the latest published release. See [validation and research status](docs/research_status.md).

## Choose a configuration

| Configuration | Purpose |
| --- | --- |
| [LIN-only example](esphome/examples/precision_plex_lin_analyzer.yaml) | LIN telemetry and native output, motion, and generator actions |
| [BLE-capable example](esphome/examples/precision_plex_lin_ble.yaml) | The same LIN functions plus the bridge BLE awning-light pilot |

**LIN-only example pin:** the checked-in example currently references `v0.6.9`, despite its v0.6.10 project label. For a v0.6.10 installation, explicitly change its external-component source to:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/jfmoots/esphome_precision_plex_lin
      ref: v0.6.10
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

The shipped [Workbench dashboard](dashboards/lin_workbench.yaml) is an installation-specific example. The live reference dashboard contains additional research notes; see [dashboard and capture guidance](docs/workbench.md).

Keep factory controls and interlocks intact. Observe motion directly and verify the physical result after an unconfirmed stop.
