# ESPHome Precision Plex LIN v0.6.20 - Receiver restart and OTA continuity

The PMM receiver now provides a **Restart Receiver** button. Before a native OTA upload blocks CAN processing, it captures the last valid stationary interval and completed travel checkpoint for each slide. Only a successful update and orderly shutdown can use the snapshot. The existing 15-second clock allowance includes upload time. Slow transfers, missing idle evidence or controller resets can still return the position source to `time`.

The receiver now checks stored diagnostics every 120 seconds so the records normally remain within HA's 150-second freshness limit. These reads do not clear codes. Use Precision Plex v5.5.39, keep HA and the injector online and idle for at least 20 seconds before rebooting, and wait for live telemetry to return. Verify positions after reconnecting. Check the physical endpoints before any manual calibration.

Set the receiver package references and `plex_ref` to `v0.6.20` in ESPHome Builder. Install only on the PMM receiver. The receiver reports build 022.0. Keep the injector at v0.6.18 build 020.0.
