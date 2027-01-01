# ESPHome Precision Plex LIN v0.6.14 - Slide controller health

Build 017.1 adds 12 read-only diagnostics per slide to the combined PMM receiver, for 36 new entities across the sofa, wardrobe and bedroom.

- See the output fault latch and forward and reverse permissions from CAN broadcasts.
- Monitor controller uptime, regulator voltage, transmit and receive overflows, firmware build time and PCB identifier.
- Inspect motion, ignition and parking brake settings as raw codes. They do not indicate current vehicle conditions.

The [full Workbench](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.14/dashboards/lin_workbench.yaml) now includes Slides. Existing dashboards can replace just the [Slides view](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.14/dashboards/sofa-diagnostics-view.yaml). Keep your own entity IDs and MAC labels.

Build the [ACK receiver package](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.14/docs/pmm-receiver.md#7-install-the-combined-firmware) with your own ESPHome secrets. Allow about a minute of idle time for the first readings. No integration or injector update is required. No slide movement, fault clearing or controller setting writes were added.

The development build received all nine additional PID replies from each of three Lippert 697096 controllers. A [bedroom extension capture](https://github.com/jfmoots/esphome_precision_plex_lin/blob/v0.6.14/docs/lippert-capture.md#bedroom-extension-with-simultaneous-lin-and-can-capture) shows continued LIN holds after CAN drive stopped. Timing and movement controls are unchanged. The release is distributed as source.
