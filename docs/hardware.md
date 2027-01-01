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

## Optional Lippert CAN bus

[CAN wiring, daisy chains and termination](pmm-receiver.md#5-add-the-lippert-can-cable) covers J5, both 697096 data ports, JP1 and the far-end plug. See [GitHub package setup](pmm-receiver.md#7-install-the-combined-firmware).

## Dedicated PMM receiver

[Complete receiver build guide](pmm-receiver.md)

The [ESP32-S3 receiver example](../esphome/examples/pmm-lin-rx.yaml) targets
SK Pang ESP32S3-CAN-LIN. Check the revision-specific JP3 notes in the guide above. The working COM1 Cat5 lead
uses solid green for +12 V (J6 pin 4), white/green for ground (3) and solid
blue for LIN (2). Leave pin 1 empty. Verify the actual cable before connecting.
These colors describe one installation. They do not define a universal RJ pinout.

GPIO3 receives at 19200 baud. GPIO10 holds TXD high before GPIO46 enables the
transceiver. Use receive_only on a dedicated node. It disables UART writes and
TP mute in the entire build, while retaining command observation. No command
actions are exposed. It does not physically isolate TXD.

Configure wifi_ssid, wifi_password, pmm_api_key (32 random bytes encoded in
base64) and pmm_ota_password in ESPHome secrets. The receiver-stable Git
branch is fetched at build time. Build and install in ESPHome Builder to
update. No automatic flashing occurs. The receiver publishes schema 1 on
esphome.precision_plex_pmm_snapshot with bridge ID pmm-lin-rx. Use the
separate injector option in Precision Plex. Keep the existing TP firmware
for local slot timing, interlocks, command receipts and lease handling.
