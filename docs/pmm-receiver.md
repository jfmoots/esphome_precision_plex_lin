# Build a Precision Plex LIN receiver for a spare PMM port

The SK Pang board already includes the ESP32-S3, LIN transceiver and power supply. Flash the [receiver YAML](../esphome/examples/pmm-lin-rx.yaml), make a three-wire pigtail and plug it into an unused PMM communications port. No soldering or modification to the wireless touchpad is needed for reception.

```text
PMM COM1 ── 12 V, ground, LIN ── SK Pang J6 ── Wi-Fi ── Home Assistant
                                                      │
Wireless TP on its own port ── existing injector ───────┘
```

The upper path supplies coach readings. The lower path handles optional native commands. A separate port removes the receiver's dependence on power at the touchpad. The PMM still has to be awake and sending traffic.

## Parts

- [SK Pang ESP32S3-CAN-LIN](https://www.skpang.co.uk/products/esp32s3-can-and-lin-bus-board), Rev B, with its LIN terminal connector
- Short Cat5 cable, a six-position **6P6C** modular plug compatible with the cable's conductor type and diameter, and a matching crimper. Check for six contacts on plugs sold as RJ11 or RJ12.
- USB-C data cable, small screwdriver, multimeter, insulation for unused conductors and a nonconductive enclosure with strain relief
- Optional passive breakout for checking a spare PMM port

The reference build used COM1 on a Georgetown GT5 34M5. Check your board against the [Rev B schematic, sheet 2](https://cdn.shopify.com/s/files/1/0563/2029/5107/files/ESP32S3_CAN_LIN_rev_B.pdf?v=1756994346). Use **J6 LIN** and leave **JP3 open**. Closing JP3 adds a master pull-up. Leave the CAN connection unused.

## 1. Flash over USB first

1. Leave the coach cable disconnected. In ESPHome Builder create a device named `pmm-lin-rx`. Replace its YAML with the [complete example](../esphome/examples/pmm-lin-rx.yaml).
2. In Builder's secrets file, keep your existing Wi-Fi entries and add unique receiver credentials. Replace every placeholder below. Generate the API key with `openssl rand -base64 32` and the OTA password with `openssl rand -hex 24`. Keep both private.

   ```yaml
   wifi_ssid: "your 2.4 GHz network"
   wifi_password: "your Wi-Fi password"
   pmm_api_key: "generated base64 key"
   pmm_ota_password: "generated OTA password"
   ```

3. Validate and install via USB-C. If building on another machine, download the factory image and use [ESPHome Web](https://web.esphome.io/) from a supported browser connected to the board.
4. Add the discovered ESPHome device under **Settings → Devices & services** in Home Assistant. Enter the API encryption key. Confirm that Wi-Fi signal and uptime update. Zero valid frames is expected on USB alone.

The example sets 19,200 baud, 8N1 and GPIO3 RX. It holds GPIO10 high before enabling the LIN transceiver on GPIO46. Keep `receive_only: true` and omit the UART TX pin. This disables command transmission in the component. The transceiver remains electrically capable of driving LIN.

## 2. Make the pigtail

**Use this table for the board end.** It records the working Cat5 cable. Follow the J6 labels or pin numbers because the apparent order reverses when you turn the connector over.

| J6 pin | Function | Working wire | Reference reading to coach negative |
| --- | --- | --- | --- |
| 4 | Supply | Solid green | +12.56 V |
| 3 | Ground | White with green stripe | 0 V |
| 2 | LIN | Solid blue | 7–9 V average during traffic |
| 1 | Unused | Leave empty | — |

### Establish the modular plug order

The wire colors above depend on the crimp. The original cable's blade order was never continuity-verified. **Do not use the breakout terminal numbers as plug positions.** A reversed lead can put supply voltage on the wrong wire.

1. Hold the plug with gold blades facing you, latch behind and cable down. Label the six positions A through F from left to right on a sketch.
2. If copying a working cable, unplug both ends and use continuity to identify the three blades going to J6 pins 4, 3 and 2. Otherwise, map the disconnected breakout and lead to the six blades using continuity. Match those positions to the documented supply, ground and LIN on your PMM. Only use resistance or continuity on disconnected, unpowered wiring.
3. Crimp the plug with green, white/green and blue in the identified supply, ground and LIN positions. Use spare conductors to fill the other slots as needed. Insulate each unused end separately. Do not tie duplicates together.
4. With the board disconnected, check the finished lead for shorts. Verify the voltages on the separated board-end conductors using DC volts and a known coach negative. Use insulated probes. Verify supply polarity between green and white/green. A zero reading alone cannot identify ground, and a DC average alone cannot prove LIN. If the pinout is uncertain, confirm against a known working lead or manufacturer wiring diagram before connecting.
5. Unplug the lead from the PMM before securing the wires in J6. Keep bare copper inside the terminals and tug-test each wire.

On the Siemens eight-position breakout used here, 1 and 8 were open, 2 and 6 read 12.56 V, 3, 5 and 7 read 0 V, and 4 varied between 7 and 9 V. Those observations apply to that adapter and cable.

The board's specified supply range is **7–14 V**. Verify the port can supply the board and stays within that range during charging. Use suitable protected power if necessary. Power comes from the supply conductor. The LIN signal is data only.

## 3. Plug in and verify

Disconnect USB. Secure the board, leave the antenna clear of metal and plug the pigtail into the verified spare port. Check **Valid LIN frames per 5 seconds** after Wi-Fi reconnects. Our build reported **500–501 frames per five seconds**, about 100 per second. Other PMM schedules may differ.

| Symptom | First check |
| --- | --- |
| Works on USB, offline on COM1 | Check plug orientation and voltage across J6 pins 4 and 3. |
| Online with zero frames | Check the blue wire on J6 pin 2, JP3 open, PMM activity and common ground. |
| Frames present but coach readings stale | Check the receiver ID and the event `esphome.precision_plex_pmm_snapshot`. |
| Readings fresh but commands unavailable | Check the wireless TP injector's heartbeat, service names and local LIN connection. |

## 4. Select the receiver in Home Assistant

For a split installation use [Precision Plex v5.5.29 or newer](https://github.com/jfmoots/Precision_Plex/releases/tag/v5.5.29). Configure the **existing** Precision Plex entry. Set **ESPHome LIN bridge ID** to `pmm-lin-rx` and **ESPHome LIN injector ID** to the existing TP node's YAML bridge ID. Leave Bluetooth re-pairing unchecked. The v0.6.11 injector can stay installed.

Confirm that LIN Workbench reports fresh core, output, power and both HVAC groups. Verify injector readiness separately. No motion or generator command is needed to check the installation.

To revert, put the original bridge ID back in the bridge field and clear the injector field. For future receiver updates, build and install in ESPHome Builder. The example tracks `receiver-stable`. Pin `ref: v0.6.12` to reproduce this release.
