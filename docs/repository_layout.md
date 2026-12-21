# Repository Layout

```text
README.md
CHANGELOG.md

docs/
  architecture.md
  hardware.md
  installation.md
  README.md                    Documentation index
  commands.md                  Native action contract and result handling
  workbench.md                 Dashboard and capture guidance
  research_status.md           Published versus experimental status
  repository_layout.md
  protocol/                    Reverse-engineered PID references

dashboards/
  lin_workbench.yaml           Home Assistant research dashboard

esphome/
  components/
    precision_plex_lin/
      __init__.py              ESPHome schema and code generation
      precision_plex_lin.h     Component lifecycle and UART adapter
      precision_plex_lin.cpp
      version.h
      analyzer.h               Stream parser, learner, and flight recorder
      coach_state.h            Decoded state and freshness tracking
      command_intent.h         Normalized PID1F/PID5E intent edges
      pid32.h                  Output and movement bitmap
      pid37.h                  HVAC telemetry
      ba.h                     Coach/generator telemetry
      ec.h                     Coach power flags
      pid1f.h                  Touchscreen command learner
      scheduler.h              Rotating HVAC auxiliary telemetry and PID5E logging
      protocol.h               Frame, checksum, and targeted log includes

  components/wireless_tp_advertisement/  Passive advertisement watcher

  examples/
    precision_plex_lin_analyzer.yaml
    precision_plex_lin_ble.yaml
    awning_ble_test.h
    secrets.example.yaml
```

The live Workbench's rc3 host-capture helper is on the
[codex/lin-reset-trace research branch](https://github.com/jfmoots/esphome_precision_plex_lin/tree/codex/lin-reset-trace).
It is not part of the v0.6.10/main layout above.
