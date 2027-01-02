# Validation and research status

Build 015.0 promotes the RC8 slide behavior. The bedroom sends six start requests beginning in the first eligible PID5E slot, with no extra settling delay. The first transmission starts the duration clock. Stop, lease expiry and safety checks remain active through startup. Other covers retain a single start.

The bridge logs hold timing, skipped slots, renewal gaps and PID32 command status. PID32 cannot verify physical travel. RC8 field captures included bedroom extension and retraction with no missed hold slots. Sofa and wardrobe were not physically retested for this release.

Use the v0.6.11 component and matching firmware version substitution together. Existing action names and snapshot schema are unchanged.

The earlier research notes below reflect the December 21 Workbench review.

## Released and recorded

- Native LIN desired-state output, leased motion, and generator actions are implemented. Their firmware milestones are listed in [installation](installation.md).
- v0.6.9 corrected the frame/snapshot clock mismatch. Its release records compilation and post-flash source-availability checks.
- v0.6.10 ships timestamped, receive-only PID9C/PIDDD auxiliary tracking and the optional bridge BLE awning-light pilot.
- The Workbench records successful awning-light commands via native LIN, bridge BLE, and HA-host Bluetooth. It records bridge bond/GATT-cache persistence and fallback only after explicit no-send.
- Both HVAC zones have recorded host-Bluetooth setpoint writes, mode cycles, and Cool-mode fan cycles with PID37 confirmation. These validate the companion integration's host path, not bridge-native HVAC control.

## Findings that refine interpretation

- PID37 B6's high nibble is selected fan mode; the low nibble reflects operating status. Selection can change before running speed.
- Rear PID9C E1/E3 and front PIDDD D1/D3 correlate with Low/High fan activity. Some auxiliary changes precede PID37 running-state reports. Publishers and request-versus-acknowledgment ownership remain open.
- The coach recalls separate Heat and Cool setpoints. Early mode-change frames can briefly retain the outgoing target.
- The recorded generator test had usable generator power while PIDEC's AC flag stayed clear. A clear flag is not proof that no AC power is available.
- Tank-heater relay toggling does not change the touchscreen's Enabled policy. Generator action support does not imply remote AGS configuration support.

See the [protocol index](protocol/README.md) for field mappings and code-label limitations.

## Open checks

- Whole-hour rollover of the packed-BCD generator runtime. Later accumulated readings do not by themselves document the carry transition.
- Furnace blower feedback, parts of PID37 request/phase context, and auxiliary HVAC publishers.
- Battery-only HVAC transitions, Auto Heat behavior, and power-aware command rules.
- Direct HA selections and the deferred paced rear Off → Heat Pump → Cool test.
- Earlier unexpected HVAC mode changes. Later captured reconnects did not reproduce them; the cause remains unresolved.
- Long-term direct LIN HVAC ownership after the Wireless TP resumes responding.

## Research branches and pending work

| Work | Status at review |
| --- | --- |
| [codex/lin-reset-trace](https://github.com/jfmoots/esphome_precision_plex_lin/tree/codex/lin-reset-trace) at [fdbb1e8](https://github.com/jfmoots/esphome_precision_plex_lin/commit/fdbb1e853af8bf54a5651c8518392a3a109a4b88) | Workbench rc3 live-trace captures; not a published release |
| [PR #7: PID5E front fan Low test](https://github.com/jfmoots/esphome_precision_plex_lin/pull/7) | [Coach test](protocol/PID1F_COMMANDS.md#front-fan-low-on-the-wireless-slot) found no visible response. Experimental injection omitted. |

A recorded successful window, proposed test, firmware capability, and published feature are separate claims. The pending PR and rc3 branch are not enabled by the v0.6.10 examples.
