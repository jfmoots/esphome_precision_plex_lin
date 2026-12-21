# Hardware

## Reference connections

The field-tested topology is:

```text
ESP32 <-> LIN transceiver <-> Precision Plex LIN bus
```

| Function | ESP32 pin |
|---|---:|
| LIN UART receive | GPIO16 |
| LIN UART transmit | GPIO17 |
| Wireless TP FAULT/TXE claim | GPIO25 through 1 kOhm |

The ESP32, transceiver, and coach must share ground. The LIN transceiver must be
rated and powered for the coach-side LIN voltage; never connect the coach LIN
wire directly to an ESP32 GPIO.

## Wireless TP claim line

GPIO25 is connected through a 1 kOhm resistor to the Wireless TP MCP2004E
FAULT/TXE test pad. Firmware uses open-drain-style behavior:

- Drive low briefly to prevent the factory Wireless TP from answering its
  PID5E response slot.
- Return the GPIO to input/high-impedance immediately after the injected
  response.
- Never drive this line high.

The current native output, leased awning/slide, and generator actions use this
PID5E claim mechanism. The component releases the claim during setup and after
bounded command handling. The raw diagnostic toggle also uses this path; it
transmits a real command.

See [command actions](commands.md) for supported operations and result handling.
These mappings and GPIO assignments describe the reference installation, not a
universal Precision Plex wiring harness.
