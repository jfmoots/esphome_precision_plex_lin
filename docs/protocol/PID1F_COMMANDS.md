# PID1F Touchscreen Commands

PID1F is the Precision Plex touchscreen command channel. Commands observed so far are momentary, high-level semantic commands. The PMM performs interlocks, sequencing, and output actuation after receiving the command.

## Confirmed command map

| Payload | Command | Evidence |
|---|---|---|
| `3F 00` | Idle / ready | Repeating idle frame |
| `00 00` | Awning light toggle | PID32 Byte 0 `0x01` toggles |
| `04 00` | Water heater toggle | PID32 Byte 0 `0x10` toggles |
| `06 00` | Tank heater toggle | PID32 Byte 0 `0x40` toggles; touchscreen ownership limits external control |
| `07 00` | Water pump toggle | PID32 Byte 0 `0x80` toggles |
| `49 00` | Patio awning retract | PID32 awning retract motion bit |
| `4A 00` | Patio awning extend | PID32 awning extend motion bit |
| `4F 00` | Sofa slide retract | PID32 sofa retract motion bit |
| `50 00` | Sofa slide extend | PID32 sofa extend motion bit |
| `51 00` | Wardrobe slide retract | PID32 wardrobe retract motion bit |
| `52 00` | Wardrobe slide extend | PID32 wardrobe extend motion bit |
| `53 00` | Bedroom slide retract | PID32 bedroom retract motion bit |
| `54 00` | Bedroom slide extend | PID32 bedroom extend motion bit |

The lower initial forms `09/0A`, `0F/10`, `11/12`, and `13/14` and their
corresponding `+0x40` active forms are normalized to the same logical movement.
Repeated holds are ignored. An idle `3F 00` publishes a release only when
PID1F previously announced an active motion.

## Notes

All confirmed commands currently use the form `XX 00`, suggesting byte 0 is the command opcode and byte 1 is unused or reserved for these actions.

Motion commands are grouped in the `0x49` through `0x54` range, with gaps that may represent unsupported hardware, stop/cancel functions, service functions, or other coach-specific commands.

## Retired timing-race work

Earlier builds attempted PID1F timing sweeps to beat the touchscreen response slot. That approach is retired. The current architecture uses the Wireless TP PID5E slot and the MCP2004E FAULT/TXE claim line instead of racing an installed controller.

## HVAC fan commands (observed 2026-12-13)

| Payload | Checksum | Observation |
|---|---|---|
| `3E 81` | `21` | Front fan Low. Held on every PID1F poll for ~6 s (67 frames) until PID37 zone 1 B6 reached `0x11`, then `3F 00`. |
| `3E 85` | `1D` | Seen after front fan High was selected (B6 `0x30`). Needs a dedicated capture. |

The `3E` prefix matches the PID5E generator family (`3E 02/03/0A/0B`). The
second byte may be nibble-packed: high nibble `8` for the HVAC group, low nibble
`1` for Low and `5` for High. One capture each is not enough to confirm.

PID37 changed before PID1F left idle. In the Low capture, B6 went `00` → `10`
2.6 s before the first `3E 81`. The touchscreen appears to set its own HVAC
state first and then request the action, as with the tank heater.

### PID5E injection result (2026-12-13, build 014.4)

The PMM ignored `3E 81` on the Wireless TP slot. With the front zone Off:

- Single frame: one `3E 81 E1`, bus echo confirmed. No change.
- Hold: 89 consecutive `3E 81 E1` responses over 8.0 s, then `3F 00 62`.
  PID37 front B4/B6 stayed `00`/`00`, PID32 was unchanged, PID1F stayed idle,
  and the touchscreen display did not react.

Unlike the tank heater, the PMM took no visible action at all. Either the PMM
accepts HVAC requests only from the touchscreen's PID1F slot, or `3E 81` is a
touchscreen announcement rather than the actuation command. HVAC is not
controllable through PID5E.

## Generator commands

The Bluetooth-to-LIN generator commands were observed on PID5E. See the
[PID5E generator captures](PID5E_BLE_BRIDGE.md#observed-generator-commands).
The touchscreen's PID1F generator commands remain unmapped.
