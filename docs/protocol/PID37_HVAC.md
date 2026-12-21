# PID37 - HVAC status

PID37 has eight payload bytes. Zone 1 is Front and zone 2 is Rear on the reference Georgetown GT5 34M5.

| Payload | Legacy label | Meaning |
| --- | --- | --- |
| D0 | B3 | Zone: 01 Front, 02 Rear |
| D1 | B4 | Selected mode, zone-aware |
| D2 | B5 | Request, phase, or controller context |
| D3 | B6 | Selected fan mode in high nibble; running status in low nibble |
| D4 | B7 | Room temperature, °F |
| D5 | B8 | Reported setpoint, °F |
| D6 | B9 | Compressor anti-short-cycle restart delay, seconds |
| D7 | B10 | 06 observed; meaning open |

Example payload `02 21 10 47 47 41 00 06` reports Rear Cool, Auto selected with High running, room 71 °F, and target 65 °F.

## Selected mode

| Zone | Hex | Observed selection |
| --- | --- | --- |
| Front | 00 | Off |
| Front | 10 | Auto Heat |
| Front | 11 | Heat Pump |
| Front | 12 | Furnace |
| Front | 20 | Cool |
| Rear | 01 | Off |
| Rear | 11 | Heat Pump |
| Rear | 21 | Cool |

The Workbench records complete Bluetooth Next Mode cycles on both zones. **The published bridge still emits `auto_heat_candidate` for Front 10** in its string decoder; the later touchscreen observation establishes the selection name without proving all Auto Heat operating behavior.

The coach has separate remembered Heat and Cool setpoints. An initial frame after a mode transition may briefly contain the outgoing target before the recalled target arrives. Full power-loss retention remains unverified.

## Request / phase context

| Hex | Current interpretation |
| --- | --- |
| 00 | Idle, manual, or no active request |
| 01 | Heat-pump request/context |
| 10 | Cooling request/context |
| 04 | Furnace heat-active phase |
| 54 | Furnace call/ignition phase |
| 50 | Mode-dependent waiting/satisfied context; not exclusively furnace |

The decoder gives mode-specific Furnace labels where B4 is 12. Outside that mode, 50 remains a candidate generic satisfied/waiting context. Furnace phase is inferred from B5; furnace blower feedback is not confirmed.

## Fan selection and running status

B6 is two fields, not a single fan-speed enum:

| Nibble | Observed codes |
| --- | --- |
| High: selected mode | 0 Off, 1 Low, 3 High, 4 Auto; app-defined Medium 2 is not a verified Georgetown selection |
| Low: status | 0 no fan-status message, 1 Low running, 7 High running |

The Workbench front sweep matched these nibbles against advertised Bluetooth Packet C. Rear Auto stayed selected while actual speed changed.

Examples:

- `10 → 11`: Low selected before Low is running.
- `31 → 37`: High selected while Low still runs, then High runs.
- `47 → 40`: Auto remains selected as the fan becomes idle/satisfied in the recorded Cool test.
- `41 → 47 → 41`: Auto stays selected while running speed changes Low → High → Low.

The published bridge's operating-state string decoder still matches a limited set of whole-byte values. It can label an unhandled combination `unknown` while retaining the raw fan byte in `hvac_zone_N_fan_raw`. It labels 51 Heat Pump Low and 57 Heat Pump High candidate; use mode and phase as context.

## Command confirmation and auxiliary timing

PID37 is the feedback used by the companion HA integration's climate controls. A Bluetooth write acknowledgment proves delivery to Wireless TP, not that the HVAC setting applied.

See [PID76](PID76_HVAC_COMMANDS.md) for the command path and [PID9C/PIDDD](UNKNOWN_PIDS.md#pid9c-and-piddd) for earlier auxiliary observations. Battery-only transitions, direct-selection coverage, and some multi-step timing remain open checks in [research status](../research_status.md).
