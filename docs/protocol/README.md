# Precision Plex LIN protocol references

These references describe the Georgetown GT5 34M5 mappings used by published v0.6.10, supplemented by labeled Workbench observations. Other coach layouts require validation.

## Notation

Payload bytes are **D0 onward**, excluding break, sync, protected PID, and checksum. Legacy decoder labels B3, B4, etc. refer to captured-frame indices: **D0 = B3**, **D1 = B4**. Hex values are marked as code. A payload-only example excludes PID and checksum unless explicitly labeled.

| PID | Current scope | Reference |
| --- | --- | --- |
| 1F | Touchscreen intents and learner; timing-race work retired | [PID1F](PID1F_COMMANDS.md) |
| 32 | Output and direction bitmap; command confirmation | [PID32](PID32_OUTPUT_BITMAP.md) |
| 37 | Two-zone HVAC selected settings, phase and operating feedback | [PID37](PID37_HVAC.md) |
| 5E | Native output, leased motion and generator response-slot commands | [PID5E](PID5E_BLE_BRIDGE.md) |
| 76 | Wireless TP HVAC command payload; direct bridge control remains research | [PID76](PID76_HVAC_COMMANDS.md) |
| 9C / DD | Receive-only rotating rear/front HVAC auxiliary telemetry | [Auxiliary PIDs](UNKNOWN_PIDS.md#pid9c-and-piddd) |
| BA | Battery, tanks, propane and generator state/runtime | [PIDBA](PIDBA_TELEMETRY.md) |
| EC | Ignition and AC flag, with power-source limits | [PIDEC](PIDEC_COACH_FLAGS.md) |

## Protocol knowledge versus API support

An observed opcode is not automatically a supported command. Published native actions are listed in [command actions](../commands.md). In particular, tank-heater relay injection does not configure its Enabled policy, and the bridge has no released native HVAC command action.

The snapshot schema and source freshness are described in [architecture](../architecture.md). The [research-status guide](../research_status.md) records validation limits and unpublished branches.

[Legacy build history](CHANGELOG.md) preserves analyzer development through build 013.1. The [root changelog](../../CHANGELOG.md) is the current release history.
