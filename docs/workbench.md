# Precision Plex Workbench and captures

## Slide diagnostics

The HA renewal timing cards require [Precision Plex v5.5.35 or later](https://github.com/jfmoots/Precision_Plex/blob/v5.5.35/docs/dispatch.md). Each slide reports HA timing after an injector command and retains its last issue. With HA v5.5.38 the cards report the lease used for each run. Older reports default to 800 ms. Slide commands use 1,200 ms with build 020.0.

The full example includes Slides. For an existing dashboard, replace the existing Slides entry with the [standalone view](../dashboards/sofa-diagnostics-view.yaml) or append it once if absent. The combined CAN receiver supplies 20 entities per slide. The three interlock codes are configuration values, not live indicators. Adapt the entity IDs and MAC labels to your installation. The cards require Mushroom. See [receiver setup](pmm-receiver.md#7-install-the-combined-firmware).

## Dashboard example

[lin_workbench.yaml](../dashboards/lin_workbench.yaml) is a snapshot of the live MooterHome Precision Plex Workbench. Its views are Status, Coach, HVAC, Outputs, Slides and Research. The standalone Slides example is an alternative for existing dashboards. Skip it when installing the full dashboard.

1. Install Mushroom and card-mod in Home Assistant.
2. Copy the six JavaScript files in [dashboards/www](../dashboards/www) into `/config/www/`. Register each file once as a JavaScript module in Dashboard Resources using `/local/<filename>.js`. Check for existing copies first because the files also register cards used by other MooterHome dashboards.
3. Copy the [MooterHome Coach Layout theme](../dashboards/themes/mooterhome-coach-layout.yaml) into the HA themes directory and load it through the frontend theme configuration.
4. Copy the dashboard YAML into `/config/dashboards/` and register it as a YAML dashboard. Adapt the entity IDs, MAC labels, local navigation paths and the bridge device link under Research to your installation. Verify all control targets before use. The dashboard does not install HA entities, helpers or research firmware.

The integration owns decoded telemetry entities. High-frequency packet counters and raw data may be available in **Download diagnostics** rather than ordinary entity attributes. Inspect the current integration's entities before adapting cards.

## Passive 10-second flight recorder

Open the ESPHome device logs before pressing **LIN Flight Recorder 10s**. Perform the supervised action being investigated and retain the resulting `LIN_FLIGHT` log output. The recorder is passive; command-test buttons are not.

For event inspection, listen for `esphome.precision_plex_lin_snapshot` in Developer Tools → Events. Decode the JSON string in `payload`. A full snapshot carries fields omitted from compact heartbeats.

A 10-second recorder window is not a guarantee that delayed physical state or a later transition will be captured. Start logging before an action and keep observing afterward.

## Comparing HVAC timestamps

Published v0.6.10 snapshots include `pid9c_fan_changed_ms` and `piddd_fan_changed_ms`, with corresponding context/third-position fields, plus `hvac_zone_1_operating_state_changed_ms` and zone 2's equivalent.

Use timestamps from the same boot. The initial timestamp marks first observation; later timestamps mark changes. Repeated polls and rotation between positions do not advance that position's change time. Values use the same millisecond uptime clock as `uptime_ms`.

## Earlier trace research

The [original investigation](https://github.com/jfmoots/esphome_precision_plex_lin/commit/fdbb1e853af8bf54a5651c8518392a3a109a4b88) informed the [optional trace](#optional-hvac-trace). Retained rows survive a reconnect. Traffic while a device is offline remains a capture gap.

## Validation records

Record component version/build, integration version, toolchain, bridge identity, tested action, authoritative feedback, and observed physical result. Distinguish delivery, acceptance, and completed equipment behavior. Exclude credentials and installation-specific private details from shared reports.

## Travel learning

Build 018.0 adds CAN-guided full slide requests and post-release injector startup diagnostics. Inspect start-to-PID32 delay, acknowledgement margin, hold count, timeout history and the last issue for each slide. The PMM receiver remains LIN receive-only. No fault clearing or controller setting changes.

Use [Precision Plex v5.5.32](https://github.com/jfmoots/Precision_Plex/releases/tag/v5.5.32) with both ESPs. Review the [setup and safeguards](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/docs/can-full.md) before operating. Build from source with your own credentials. Supervise movement and keep the factory controls available.

[Full Workbench](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/dashboards/lin_workbench.yaml) · [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/dashboards/sofa-diagnostics-view.yaml)

A negative release offset can indicate an early manual stop. The startup cards distinguish PMM output acknowledgement from CAN drive. Adapt entity IDs to your installation.

## HA event loop

The Status and Slides views use `sensor.precision_plex_ha_loop_stalls` from [Precision Plex v5.5.37 or later](https://github.com/jfmoots/Precision_Plex/blob/v5.5.37/docs/loop-monitor.md). The Slides view shows recent incidents and nearby activity. CPU and block I/O describe the HA process, including startup. Timing overlap does not identify a cause by itself.

## ESP32 reset and memory

Add the [ESP health package](../esphome/examples/esp-health.yaml) to each ESP32 once under its existing `packages` map. For a local package use `plex_health: !include esp-health.yaml`. For a Git package, use the same repository URL with a commit containing the package and `files: [esphome/examples/esp-health.yaml]`. The component version and the diagnostics package can be pinned independently.

The Status card finds the receiver by the sofa CAN drive entity and the injector by its sofa startup entity. Adjust those two anchors for your installation. ESPHome reports the last CPU reset cause and IDF code, uptime and internal byte-addressable heap. The boot sample is taken when the diagnostic variable is constructed, before component setup. Current free memory, minimum since reset and largest contiguous free block are measured in bytes every 30 seconds and displayed in KiB. A software reset is expected after OTA. The boot sample is not total physical RAM. Historical minimums can be substantially below current free memory.

### Optional HVAC trace

For a supervised capture only, use a component revision containing `PLEX_HVAC_TRACE` and add [hvac-trace.yaml](../esphome/examples/hvac-trace.yaml) as a package. Keep INFO logging enabled. This build option records changes to PID76, PID1F and PID37 zones 1 and 2, with a 16-entry queue, drop count and 30-second baseline. It sends no HVAC commands. Log volume can affect timing. Remove the overlay and rebuild for normal use. Without the flag the trace buffer and logging code are excluded.

[The capture utility](../tools/capture_bridge_trace.py) requires aioesphomeapi and an unencrypted ESPHome API endpoint. Run `python3 tools/capture_bridge_trace.py HOST trace.log` and interrupt to stop. For encrypted nodes use ESPHome Builder logs with existing encryption. Do not disable encryption.
