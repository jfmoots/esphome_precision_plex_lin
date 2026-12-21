# PIDEC - Coach flags

Four payload bytes; the decoder reads two bits in **D2 / legacy B5**.

| Mask | Published field | Interpretation |
| --- | --- | --- |
| 0x01 | `ignition_on` | Ignition on |
| 0x04 | `ac_converter_present` | Reported AC/converter-present flag |

Payload `00 80 04 00` has the AC flag set and ignition clear. D0, D1, D3 and the remaining D2 bits are unmapped.

## Power-source limits

The Workbench's recorded shore-power and battery-only observations matched the AC flag. In the generator test, the flag stayed clear while generator power was reported usable, including coach appliances and rooftop cooling.

The flag is therefore **not a proven universal detector of available 120 V power**. A clear flag does not by itself establish battery-only operation or justify blocking every HVAC command.

Ignition is a separate signal; it does not prove alternator charging or engine operation. Preserve the raw field meaning when combining it with other power diagnostics. See [research status](../research_status.md).
