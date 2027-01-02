# Installation

## Requirements and compatibility

The examples declare ESPHome **2026.6.4** as their minimum version and use an ESP32 DevKit-compatible board with the Arduino framework. BLE caching and response-capable API actions depend on the ESPHome features used by the BLE example; validate that complete example with the installed toolchain.

Use a LIN transceiver suitable for the coach electrical environment, common ground, and the claim-line wiring described in [hardware](hardware.md). HA needs the ESPHome integration and permission for this device to perform Home Assistant actions so it can publish events.

| Bridge feature | Firmware milestone | Companion Precision Plex integration milestone |
| --- | --- | --- |
| Compact heartbeat merge | v0.6.4 | v5.5.8 |
| Restart-safe full snapshots and intent age | v0.6.5 | v5.5.15 |
| Desired-state outputs and leased patio awning | v0.6.6 | v5.5.17 |
| Leased Bedroom, Sofa and Wardrobe slides | v0.6.7 | v5.5.18 |
| Native generator actions | v0.6.8 | v5.5.19 |
| Snapshot clock correction | v0.6.9 | Firmware fix; no HA update required for that correction |
| Auxiliary HVAC timestamps and bridge BLE pilot | v0.6.10 | Existing snapshot schema and action names retained |
| Bedroom startup and hold diagnostics | v0.6.11 | Timed slides with HA v5.5.28 |
| Dedicated PMM receiver | v0.6.12 | Split routing with HA v5.5.29 |
| [Three-slide CAN diagnostics](pmm-receiver.md#7-install-the-combined-firmware) | v0.6.17 | Native ESPHome sensors |

The reference installation uses Precision Plex v5.5.30. Earlier pairing milestones do not imply support for all later features.

## LIN-only configuration

1. Copy [precision_plex_lin_analyzer.yaml](../esphome/examples/precision_plex_lin_analyzer.yaml) into the ESPHome configuration directory.
2. Choose a stable, unique `lin_bridge_id` and node name. Preserve the existing name when upgrading; the example's name is specific to the reference bridge.
3. Create local `secrets.yaml` from [secrets.example.yaml](../esphome/examples/secrets.example.yaml).
4. Review the UART pins, 19200 baud, `rx_full_threshold: 1`, and GPIO25 claim-line wiring.
5. Confirm the LIN-only example's external-component pin is **v0.6.17** for the current published release. The project-version substitution alone does not select component code.
6. Retain the complete `api.actions`, snapshot event, lease-expiry event, and boot-time mute-release configuration.

Use a release tag for normal installations. With `refresh: 0s`, a moving branch is not a reliable way to track ongoing research.

## BLE-capable configuration

Check out the desired release and use [precision_plex_lin_ble.yaml](../esphome/examples/precision_plex_lin_ble.yaml) in its example directory, beside `awning_ble_test.h` and the relative `../components` directory. Copying only the YAML breaks those local dependencies.

Set `wireless_tp_mac` in local secrets. Pair the bridge using its **BLE Test Pair Wireless TP** button and the touchscreen's **Pair with Mobile** flow. The bridge bond is separate from the HA host's bond. A bonded bridge can reuse its saved bond and GATT cache after an OTA update.

This configuration adds the awning-light pilot and diagnostics. It does not add bridge-native thermostat control. See [commands](commands.md#bridge-ble-pilot).

## Validate, install, and check

Use ESPHome validation and compilation before flashing. After startup:

- Check the component log version, not just the configured project label.
- Confirm snapshot events arrive with the intended `bridge_id`.
- Check HA's Telemetry Transport, event heartbeat, LIN bus health, and individual source freshness.
- Verify that configured native API actions are available.
- Confirm decoded state against the coach controls before performing a supervised functional test.

A whole-firmware validation/compile is distinct from Markdown or YAML syntax checks. The documentation cleanup does not itself establish a new firmware build or hardware acceptance result.

## Updating an existing node

Review the [changelog](../CHANGELOG.md), select the release tag or matching local checkout, and merge required example actions/events into the local configuration. Changing only the component pin does not add missing YAML API actions.

Bind **ESPHome LIN bridge ID** in the HA integration options when more than one coach or bridge is present. Keep each bridge ID unique.

Use the factory controls to verify physical state after any ambiguous movement result. Research buttons transmit real commands; they are not part of installation validation by default.
