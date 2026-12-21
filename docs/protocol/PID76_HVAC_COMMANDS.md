# PID76 - Wireless TP HVAC commands

The PMM polls protected PID **0x76** (frame ID **0x36**). Wireless TP answers with eight payload bytes plus the enhanced checksum.

Observed payload layout:

```text
D0 zone | D1 operation | D2 value | D3 sequence | D4-D7 00
```

| Field | Observed meaning |
| --- | --- |
| Zone | 01 Front, 02 Rear |
| Operation 00 | Set target temperature in °F |
| Operation 01 | Next Mode, carrying the displayed target |
| Operation 02 | Next Fan, carrying the displayed target |
| Sequence | Shared 8-bit command sequence across zones and operations |

The legacy app's 16-byte Bluetooth write begins `55 1D 12 0B`; zero-based bytes 8–11 hold these four fields. Its final byte makes the packet sum zero modulo 256.

## Recorded behavior

The Workbench records setpoint writes, full Next Mode cycles, and Cool-mode Next Fan cycles through the HA host's bonded Bluetooth path, confirmed by PID37. A local touchscreen edit can remain in effect while Wireless TP repeats its cached command; a new sequence can apply a fresh request.

Mode and fan commands advance the current selection. The observed Front mode cycle is Cool → Off → Heat Pump → Furnace → Auto Heat → Cool; Rear is Cool → Off → Heat Pump → Cool. The traced Bluetooth path has no verified direct Furnace setter. PID37 mode code 12 is not a Bluetooth operation code for Furnace.

The companion integration manages sequencing and confirmation. Payload observations are not a substitute for its state-aware command handling.

## Bridge status and open questions

Published v0.6.10 observes PID76 but has **no supported native HVAC command action**. Its BLE helper is for the awning light.

A direct LIN setpoint test applied the target while the bridge owned the slot, but later feedback reverted after normal responses resumed. Long-term ownership and the cause of that reversion remain open.

Later reconnect captures retained cached Next Mode without reproducing an earlier unexpected mode change. They do not establish its cause. The rc3 trace branch and pending tests are described in [research status](../research_status.md).
