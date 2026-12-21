# PID5E Wireless TP / BLE Bridge

PID5E is the Wireless TP response slot. The PMM polls PID5E and the Wireless TP normally answers with idle/housekeeping or a queued BLE command.

## Confirmed observations

| Payload | Meaning |
|---|---|
| `3F 00 62` | Idle / bridge ready |
| `B0 02 EE` | Wireless TP housekeeping pulse |
| `B1 01 EE` | Wireless TP housekeeping pulse |
| `00 00 A1` | Awning-light toggle command |

## Observed motion command sequence

Dedicated BLE movement captures on 2026-07-20 showed a consistent two-phase
PID5E sequence. Each movement began with one lower opcode and was followed by
the corresponding opcode plus `0x40`, repeated while the movement remained
active.

| Movement | Initial observed payload | Repeated active payload |
|---|---|---|
| Patio awning retract | `09 00` | `49 00` |
| Patio awning extend | `0A 00` | `4A 00` |
| Sofa retract | `0F 00` | `4F 00` |
| Sofa extend | `10 00` | `50 00` |
| Wardrobe slide retract | `11 00` | `51 00` |
| Wardrobe slide extend | `12 00` | `52 00` |
| Bedroom slide retract | `13 00` | `53 00` |
| Bedroom slide extend | `14 00` | `54 00` |

These captures establish the observed payloads and shared `3F 00` release.
Native leased patio-awning control shipped in v0.6.6 and slide control in
v0.6.7. The current lifecycle includes local state checks, renewable leases,
and PID32 start/stop feedback; use [the native actions](../commands.md).

## Observed generator commands

Bluetooth captures on November 25, 2026 showed three consecutive PID5E
responses per button press, followed by the shared idle response `3F 00 62`.

| Command | Payload | Checksum | PIDBA acceptance and outcome |
|---|---|---|---|
| Manual Start | `3E 02` | `61` | Manual Starting, then briefly Running |
| Manual Stop | `3E 03` | `60` | Manual Stopping, then Idle/Off |
| AutoStart | `3E 0A` | `59` | Auto Starting, then Running |
| AutoStop | `3E 0B` | `58` | Auto Stopping, then Idle/Off |

PID32's running bit pulsed during the managed start while the engine was
quiet. Use the PIDBA state to distinguish acceptance from completion.
Native LIN generator control shipped in v0.6.8; its release records all four
actions verified on the deployed coach. Acceptance is not sequence completion.

## v0.6.3 observation behavior

The bridge now observes this channel without publishing every repeated frame:

- the initial and active opcode forms produce one `motion_start` event;
- repeated active/hold frames are ignored;
- `3F 00` produces `motion_stop` only for motion active on PID5E;
- `B0 02` and `B1 01` remain housekeeping and produce no intent;
- a locally injected PID5E payload is observed at transmit time and a matching
  echo does not create a second event.

The observer itself is passive. Current native motor actions are a separate
bounded command path added after v0.6.3.

## Proven claim/injection path

The Wireless TP uses an MCP2004E LIN transceiver. Pulling its FAULT/TXE test pad low temporarily disables the Wireless TP LIN transmitter without powering down the module.

Build 011.0 proved the following sequence:

1. Queue a PID5E command.
2. Pull FAULT/TXE low from ESP GPIO25 through a 1k resistor.
3. Wait for the PMM PID5E header `00 55 5E`.
4. Send the command payload and checksum immediately.
5. Release FAULT/TXE so the Wireless TP resumes normal operation.

The awning-light command works repeatedly using PID5E payload `00 00` and checksum `A1`. The Wireless TP/BLE entities resynchronize immediately after release.

## Diagnostic toggle and current native control

The historical command-path test remains available:

```text
LIN Test PID5E Muted Awning Light Toggle
```

This sends a real toggle. The current examples also include output and motion
commissioning buttons; they are not passive diagnostics. Use the integration's
normal desired-state actions for routine operation.

## Tank-heater finding

Payload `06 00` was learned from PID1F as tank-heater toggle. Muted PID5E injection proved that the PMM accepts this command and briefly turns the tank heater on. The touchscreen then reasserts its own internally configured state and turns it back off.

The relay toggle does not change the touchscreen's **Enabled** policy and can
be overridden on its next poll. The temporary test button was removed in build
012.0, and the current native output action does not support tank heater.
Workbench cargo review found no Wireless TP write path for Enabled; that is a
reference-coach finding rather than proof about every Precision Plex model.
