# Unknown / Auxiliary PIDs

## Validation watch: generator runtime rollover

PIDBA now decodes the complete generator runtime from data bytes 1-3 and the
page low nibble. The historical `125.4` LIN value matched Bluetooth. A recorded whole-hour
carry transition remains an open field check; later accumulated readings alone
do not document it.

## PID76

The Wireless TP HVAC command layout and host-Bluetooth tests are now described
in [PID76](PID76_HVAC_COMMANDS.md). Both zones have recorded setpoint, mode-cycle,
and Cool-mode fan-cycle tests. Direct bridge HVAC ownership remains research.

## PID9C and PIDDD

The payloads seen start with `3E` and rotate through three positions.

| Position | Rear PID9C D1 | Front PIDDD D1 |
|---|---|---|
| Fan | `E0` idle, `E1` Low, `E3` High | `D0` idle, `D1` Low, `D3` High |
| Context | `E4` before rear cooling, `E5` during the rear cooling sweep | `D4` observed, meaning open |
| Third | `E6`, meaning open | `D6`, meaning open |

In the manual High tests, rear `E3` led the first PID37 report of actual
High by about 2.7 seconds. Front `D3` led actual High by 1.78 seconds. The
publishers and whether the frames carry requests or acknowledgments remain open.

### Home Assistant event

Listen for `esphome.precision_plex_lin_snapshot` in Developer Tools → Events.
In the event's JSON-encoded `payload`, a full snapshot contains
`pid9c_fan`, `pid9c_context`, and `pid9c_third` for the rear and the same
fields prefixed with `piddd` for the front. Values are unsigned decimal bytes
(for example, `227` is `E3`). Each observed position has a companion
`_changed_ms` field. Poll repeats and the rotation itself leave the position's
timestamp intact. Unmapped values remain available in the raw flight capture.

Compare `pid9c_fan_changed_ms` with `hvac_zone_2_operating_state_changed_ms`
for the rear or `piddd_fan_changed_ms` with
`hvac_zone_1_operating_state_changed_ms` for the front. All use the same
millisecond uptime clock as `uptime_ms`. Compare values from the same boot
using unsigned 32-bit differences for clock rollover. An initial timestamp
marks the first observation. Afterward it marks the last change in that
position or operating state. Normal heartbeats stay compact.

## Interpretation limits

The fan correlations are recorded observations, not proof of which module
publishes the slot or that transmitting the same value will command a fan.
The v0.6.10 auxiliary decoder remains receive-only. See
[research status](../research_status.md) for pending tests.
