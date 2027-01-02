# CAN-guided full slide travel

## Compatibility and rollout

This is a supervised feature for the reference split installation. It activates when the selected receiver is `pmm-lin-rx` and the injector is `esphome-web-055454`. These are also the sample IDs. Review them before updating. Other IDs retain timed operation. Match the receiver and observer entities described in the [integration guide](https://github.com/jfmoots/Precision_Plex/blob/v5.5.38/docs/travel.md). Verify each controller MAC and direction separately. Full requests with missing CAN diagnostics are refused in this mode.

1. Keep the slides idle. Install Precision Plex v5.5.38 via HACS and restart. Keep a working v0.6.16 PMM receiver and update the injector to v0.6.18.
2. Use the [combined receiver](pmm-receiver.md#7-install-the-combined-firmware) with the correct MACs, approved CAN wiring and termination. Use the ACK package only on an identified bus.
3. The [injector example](../esphome/examples/precision_plex_lin_analyzer.yaml) includes [startup diagnostics](../esphome/examples/injector-startup.yaml). Keep the include beside the YAML or import the example as a Git package. Retain the installation's pins, secrets and node IDs. LIN-only injectors must use the matching component version.
4. Load the [Workbench](workbench.md). Match entity IDs, including the injector prefix in the startup cards. Verify online controllers, clear output latches, no active faults, fresh injector feedback and `full_travel_mode: can_drive` before testing.

## Operation

Keep the coach secured and level, maintain clearances, supervise all travel and keep factory controls available. Follow the [Lippert operating instructions](https://lci-support-doc.s3.amazonaws.com/manuals/slideouts/slimrack/ccd-0004330.pdf). Never rely on this feature for obstruction detection.

The HA cover's full open/close and 100/0 requests may continue beyond the normal estimate. HA waits for a new matching drive cycle. On its stop HA requests release before checking endpoint confidence. A stop can also mean a fault. An inferred endpoint is not a physical limit switch. Existing calibration still controls jog and intermediate moves. The awning is excluded.

The injector retains its 350 ms PID32 startup check after the final start and a 1,200 ms slide command lease. HA only renews a running CAN request on progressing travel samples. A 1,000 ms gap in those samples, faults, reversal or lost control interrupts the run. The receiver's own CAN offline check can take three seconds. Drive must begin within 2.5 seconds. Emergency maximums are 30 seconds for wardrobe and 45 seconds for bedroom and sofa. These are test limits, not manufacturer ratings.

If LIN is unavailable before dispatch or explicitly reports no transmission, HA can use direct Bluetooth while retaining CAN supervision. Bluetooth release relies on HA and the touchscreen connection. The injector lease does not protect this path. An uncertain LIN outcome does not trigger a Bluetooth retry.

## Diagnostics

PID32 reports PMM directional output. CAN reports controller drive. The injector publishes timing and error counters after release, with separate last-attempt and last-issue records per slide. Counters reset on reboot. All slides use up to six start requests before hold. Cancellation, lease loss and safety checks can end the sequence early. The awning uses one start. Compare the final start to the acknowledgement deadline. The previous issue survives a successful retry.

The development build was exercised on the wardrobe in both directions via LIN. Validate the other slides and Bluetooth path under direct supervision. Release tests use simulated inputs.
