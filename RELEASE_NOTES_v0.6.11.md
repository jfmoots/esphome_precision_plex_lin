# ESPHome Precision Plex LIN v0.6.11 - Slide startup and hold diagnostics

Build 015.0 promotes the RC8 slide behavior. The bedroom sends six start requests beginning in the first eligible PID5E slot, with no extra settling delay. The first transmission starts the duration clock. Stop, lease expiry and safety checks remain active through startup. Other covers retain a single start.

The bridge logs hold timing, skipped slots, renewal gaps and PID32 command status. PID32 cannot verify physical travel. RC8 field captures included bedroom extension and retraction with no missed hold slots. Sofa and wardrobe were not physically retested for this release.

Use the v0.6.11 component and matching firmware version substitution together. Existing action names and snapshot schema are unchanged.
