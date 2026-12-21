# PIDBA - Coach Telemetry

PIDBA reports coach telemetry including house battery, tanks, propane, and generator state/runtime information.

## Confirmed byte / nibble mapping

| LIN field | Decode |
|---|---|
| D0 high nibble | Generator state |
| D0 low nibble | Generator runtime tenths digit |
| D1-D3 | Generator whole hours, little-endian packed BCD |
| D4 / legacy B7 | House battery voltage |
| D5 high nibble | Propane |
| D5 low nibble | Fresh tank |
| D6 high nibble | Black tank |
| D6 low nibble | Grey tank |

## Scaling

```text
Battery voltage = raw D4 / 16.0
```

## Generator runtime

The complete counter is formed from three little-endian packed-BCD bytes plus
the page low nibble. Every BCD nibble is validated before publication.

```text
PIDBA data: 14 25 01 00 D0 30 00 FF
state:      0x1 = running
whole:      00 01 25 BCD = 125 hours
tenths:     0x4 = 0.4 hours
runtime:    125.4 hours
```

This value matches the independently decoded Bluetooth runtime. A recorded whole-hour rollover remains an open field check. The historical
`125.9 -> 126.0` example describes the carry to observe, not a current runtime
or a scheduled future test.

## Tank code

```text
0x0 = 0%
0x2 = 33%
0x4 = 67%
0x6 = 100%
```

## Propane code

```text
0x0 = 0%
0x1 = 25%
0x3 = 50%
0x5 = 75%
0x6 = 100%
```

## Generator state and limits

D0 high-nibble codes include 0 Idle/Off, 1 Running, 4 Manual Starting,
5 Manual Stopping, 6 Auto Starting, and 7 Auto Stopping. Request acceptance
and completed engine operation are separate observations.

PID32 D6 bit 0x40 can pulse during a managed start; use PIDBA context when
interpreting acceptance and sequence completion. Native actions do not configure
the touchscreen's AGS policy. D7 and the separate 80 page remain open.
