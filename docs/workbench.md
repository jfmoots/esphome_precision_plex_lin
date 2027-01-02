# Precision Plex Workbench and captures

## Slide diagnostics

The HA renewal timing cards require [Precision Plex v5.5.35 or later](https://github.com/jfmoots/Precision_Plex/blob/v5.5.35/docs/dispatch.md). Each slide reports HA timing after an injector command and retains its last issue. With HA v5.5.38 the cards report the lease used for each run. Older reports default to 800 ms. Slide commands use 1,200 ms with build 020.0.

The full example includes Slides. For an existing dashboard, replace the existing Slides entry with the [standalone view](../dashboards/sofa-diagnostics-view.yaml) or append it once if absent. The combined CAN receiver supplies 20 entities per slide. The three interlock codes are configuration values, not live indicators. Adapt the entity IDs and MAC labels to your installation. The cards require Mushroom. See [receiver setup](pmm-receiver.md#7-install-the-combined-firmware).

## Dashboard example

[lin_workbench.yaml](../dashboards/lin_workbench.yaml) is an optional Home Assistant dashboard with Status, Coach, HVAC, Outputs, Research, and Slides views. Replace its reference-installation entity IDs with the actual entities in the target installation.

The live reference Workbench has additional notes, climate cards, source-health diagnostics, and experiments that are not all included in this example. Installing the example does not install those local helpers or research firmware.

The integration owns decoded telemetry entities. High-frequency packet counters and raw data may be available in **Download diagnostics** rather than ordinary entity attributes. Inspect the current integration's entities before adapting cards.

## Passive 10-second flight recorder

Open the ESPHome device logs before pressing **LIN Flight Recorder 10s**. Perform the supervised action being investigated and retain the resulting `LIN_FLIGHT` log output. The recorder is passive; command-test buttons are not.

For event inspection, listen for `esphome.precision_plex_lin_snapshot` in Developer Tools → Events. Decode the JSON string in `payload`. A full snapshot carries fields omitted from compact heartbeats.

A 10-second recorder window is not a guarantee that delayed physical state or a later transition will be captured. Start logging before an action and keep observing afterward.

## Comparing HVAC timestamps

Published v0.6.10 snapshots include `pid9c_fan_changed_ms` and `piddd_fan_changed_ms`, with corresponding context/third-position fields, plus `hvac_zone_1_operating_state_changed_ms` and zone 2's equivalent.

Use timestamps from the same boot. The initial timestamp marks first observation; later timestamps mark changes. Repeated polls and rotation between positions do not advance that position's change time. Values use the same millisecond uptime clock as `uptime_ms`.

## rc3 live trace research

The Workbench links [codex/lin-reset-trace](https://github.com/jfmoots/esphome_precision_plex_lin/tree/codex/lin-reset-trace), commit [fdbb1e8](https://github.com/jfmoots/esphome_precision_plex_lin/commit/fdbb1e853af8bf54a5651c8518392a3a109a4b88), for v0.6.11-rc3 and its host-side capture helper.

That branch's `tools/capture_bridge_trace.py`, `LIN_TRACE`, and `LIN_DIAG` workflow are not in published v0.6.10 or current main. Use the branch's own instructions when deliberately testing it. Do not copy a live Workbench command with another installation's address or capture path.

Retained rows survive a listener reconnect; bus traffic while a bridge is down is a capture gap. The successful recorded rc3 windows do not establish that reset investigation is complete. See [research status](research_status.md).

## Validation records

Record component version/build, integration version, toolchain, bridge identity, tested action, authoritative feedback, and observed physical result. Distinguish delivery, acceptance, and completed equipment behavior. Exclude credentials and installation-specific private details from shared reports.

## Travel learning

Build 018.0 adds CAN-guided full slide requests and post-release injector startup diagnostics. Inspect start-to-PID32 delay, acknowledgement margin, hold count, timeout history and the last issue for each slide. The PMM receiver remains LIN receive-only. No fault clearing or controller setting changes.

Use [Precision Plex v5.5.32](https://github.com/jfmoots/Precision_Plex/releases/tag/v5.5.32) with both ESPs. Review the [setup and safeguards](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/docs/can-full.md) before operating. Build from source with your own credentials. Supervise movement and keep the factory controls available.

[Full Workbench](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/dashboards/lin_workbench.yaml) · [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/dashboards/sofa-diagnostics-view.yaml)

A negative release offset can indicate an early manual stop. The startup cards distinguish PMM output acknowledgement from CAN drive. Adapt entity IDs to your installation.

## HA event loop

The Status and Slides views use `sensor.precision_plex_ha_loop_stalls` from [Precision Plex v5.5.37 or later](https://github.com/jfmoots/Precision_Plex/blob/v5.5.37/docs/loop-monitor.md). The Slides view shows recent incidents and nearby activity. CPU and block I/O describe the HA process, including startup. Timing overlap does not identify a cause by itself.
