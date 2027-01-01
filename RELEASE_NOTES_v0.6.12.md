# ESPHome Precision Plex LIN v0.6.12 - Dedicated PMM receiver

Build 016.0 adds a receive-only ESPHome configuration for the SK Pang ESP32S3-CAN-LIN Rev B. The receiver reports valid frames, Wi-Fi signal, uptime and IP address. It publishes decoded telemetry on a separate event and exposes no command actions.

Use [Precision Plex v5.5.29](https://github.com/jfmoots/Precision_Plex/releases/tag/v5.5.29) for split routing. Keep the existing wireless TP bridge for injection and command timing. The existing single-bridge configuration remains supported.

See the [wiring guide](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.12/docs/hardware.md#dedicated-pmm-receiver) before connecting. The [receiver example](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.12/esphome/examples/pmm-lin-rx.yaml) tracks receiver-stable. Set its external component ref to v0.6.12 for a pinned build. Compile with your own ESPHome secrets.
