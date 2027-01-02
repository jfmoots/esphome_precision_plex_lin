# ESPHome Precision Plex LIN v0.6.18 - Slide lease and Workbench

Build 020.0 extends the three slide leases from 800 to 1,200 ms and rejects expired renewals. The awning stays at 800 ms. Workbench shows the lease used for each slide run. Loss of communication can leave a slide commanded for up to 400 ms longer. CAN endpoint release and emergency runtime limits are unchanged. Install v5.5.38 via Marketplace and restart HA before flashing the injector from v0.6.18. Keep the existing v0.6.16 PMM receiver. Supervise movement with the factory stop ready.

[Full Workbench](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.18/dashboards/lin_workbench.yaml) · [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.18/dashboards/sofa-diagnostics-view.yaml)
