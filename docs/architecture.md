# Architecture

```text
Precision Plex LIN bus
    ↕ UART / LIN transceiver
ESP32 precision_plex_lin component
    ├── frame parsing, checksums, PID decoding and freshness
    ├── PID1F/PID5E command-intent observer
    ├── native PID5E output, leased motion and generator commands
    ├── protocol learners and flight recorder
    └── on_snapshot JSON string
            ↓ ESPHome Home Assistant event
        Precision Plex integration
            └── coach entities, availability and transport selection

Optional BLE example
    └── ESP32 ↔ Wireless TP: awning-light pilot
```

The firmware owns LIN timing, parsing, command lifecycle, and source timestamps. The example YAML defines the ESPHome API actions and forwards events. The Home Assistant integration owns user-facing lights, switches, covers, sensors, climate entities, and field-level LIN/Bluetooth preference.

## Snapshot contract

The YAML emits `esphome.precision_plex_lin_snapshot` with a `bridge_id` and a JSON-encoded `payload`. The component schema remains **1**.

Snapshots include firmware version, sequence, uptime, bus/source health, capability flags, and command-result correlation fields. A full snapshot adds decoded values, normalized command intent and age, counters, and auxiliary timing fields.

- Meaningful decoded-state, intent, or command-result changes cause a full snapshot.
- Unchanged liveness heartbeats are sent about every **two seconds**.
- A full snapshot is also sent at startup and about every **30 seconds**, allowing HA restart recovery.
- Consumers merge compact heartbeats into the last full snapshot; omitted fields are not deletions.

Firmware source-active flags use a **10-second** source age. The current HA integration additionally manages its own last-known values and four-second event-heartbeat timeout. These are different policies; a live bridge does not guarantee every PID is fresh.

The v0.6.9 clock fix keeps frame timestamps and snapshot age calculations on the same Arduino clock. Auxiliary `*_changed_ms` values and PID37 operating-state timestamps share that uptime clock. Compare values within one boot and account for unsigned 32-bit rollover.

## Intent and authoritative feedback

PID1F and PID5E each retain their own active-motion context. Initial and held forms yield one start edge; repeated holds and housekeeping are suppressed. A channel publishes release only when that channel had active motion. Local injection and its matching echo do not create duplicate intent.

Intent shows a request, not completed output. PID32 confirms outputs and motion; PIDBA confirms generator acceptance; PID37 supplies HVAC state.

## Command ownership

Native LIN actions claim the Wireless TP PID5E response slot, perform bounded command/release handling, and correlate results to the request ID. Motion leases expire locally if renewals stop. See [command actions](commands.md) and [hardware](hardware.md).

The optional BLE pilot is a separate awning-light path. It is not a general Bluetooth proxy or a released bridge HVAC implementation.
