# ESPHome Precision Plex LIN v0.6.16 - CAN-guided slide travel and injector diagnostics

Build 018.0 adds CAN-guided full slide requests and post-release injector startup diagnostics. Inspect start-to-PID32 delay, acknowledgement margin, hold count, timeout history and the last issue for each slide. The PMM receiver remains LIN receive-only. No fault clearing or controller setting changes.

Use [Precision Plex v5.5.32](https://github.com/jfmoots/Precision_Plex/releases/tag/v5.5.32) with both ESPs. Review the [setup and safeguards](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/docs/can-full.md) before operating. Build from source with your own credentials. Supervise movement and keep the factory controls available.

[Full Workbench](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/dashboards/lin_workbench.yaml) · [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.16/dashboards/sofa-diagnostics-view.yaml)
