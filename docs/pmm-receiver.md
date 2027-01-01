# Precision Plex PMM receiver and Lippert CAN wiring

The SK Pang board already includes the ESP32-S3, LIN transceiver and power supply. Flash the [receiver YAML](../esphome/examples/pmm-lin-rx.yaml), make a three-wire pigtail and plug it into an unused PMM communications port. No soldering or modification to the wireless touchpad is needed for reception.

```text
PMM COM1 ── 12 V, ground, LIN ── SK Pang J6 ── Wi-Fi ── Home Assistant
                                                      │
Wireless TP on its own port ── existing injector ───────┘
```

The upper path supplies coach readings. The lower path handles optional native commands. A separate port removes the receiver's dependence on power at the touchpad. The PMM still has to be awake and sending traffic.

For optional slide feedback, the same board receives Lippert IDS-CAN on J5. [CAN wiring and termination](#5-add-the-lippert-can-cable) · [GitHub configuration](#7-install-the-combined-firmware) · [Diagnostics](lippert-capture.md)

## Parts

- [SK Pang ESP32S3-CAN-LIN](https://www.skpang.co.uk/products/esp32s3-can-and-lin-bus-board), with LIN and CAN terminal connectors. The installed board is marked **Rev C 05/26**
- Short Cat5 cable, a six-position **6P6C** modular plug compatible with the cable's conductor type and diameter, and a matching crimper. Check for six contacts on plugs sold as RJ11 or RJ12.
- USB-C data cable, small screwdriver, multimeter, insulation for unused conductors and a nonconductive enclosure with strain relief
- Optional passive breakout for checking a spare PMM port

The reference build used COM1 on a Georgetown GT5 34M5. SK Pang publishes a [Rev B schematic](https://cdn.shopify.com/s/files/1/0563/2029/5107/files/ESP32S3_CAN_LIN_rev_B.pdf?v=1756994346). Check the labels and verify the circuit on your revision. **JP1 is CAN termination. JP3 is on the LIN side.** Sheet 2 shows JP3 adding the LIN master pull-up on Rev B. Leave it open on a Rev B receiver. The working Rev C board had JP3 fitted. We left it as found and have not verified its Rev C circuit. Do not move JP3 to terminate CAN.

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
| Online with zero frames | Check the blue wire on J6 pin 2, revision-specific JP3 setting, PMM activity and common ground. |
| Frames present but coach readings stale | Check the receiver ID and the event `esphome.precision_plex_pmm_snapshot`. |
| Readings fresh but commands unavailable | Check the wireless TP injector's heartbeat, service names and local LIN connection. |

## 4. Select the receiver in Home Assistant

For a split installation use [Precision Plex v5.5.29 or newer](https://github.com/jfmoots/Precision_Plex/releases/tag/v5.5.29). Configure the **existing** Precision Plex entry. Set **ESPHome LIN bridge ID** to `pmm-lin-rx` and **ESPHome LIN injector ID** to the existing TP node's YAML bridge ID. Leave Bluetooth re-pairing unchecked. The v0.6.11 injector can stay installed.

Confirm that Precision Plex Workbench reports fresh core, output, power and both HVAC groups. Verify injector readiness separately. No motion or generator command is needed to check the installation.

To revert, put the original bridge ID back in the bridge field and clear the injector field. For future receiver updates, build and install in ESPHome Builder. The example tracks `receiver-stable`. Set `plex_ref: v0.6.15` to pin the LIN component.

## 5. Add the Lippert CAN cable

Use the two small, adjacent CAN ports on the **697096**. Leave the larger power, switch and motor harnesses in place. The SK Pang remains powered through J6. Verify that both systems share a DC reference. De-energize the controllers and receiver, disconnect USB and verify zero volts before changing wiring, soldering or measuring resistance. Keep the slide paths clear and prevent unintended operation.

For the three-controller chain, use one J5 lead, two straight-through jumpers and one end plug. That takes six two-position cable housings, twelve matching female contacts and a 120 Ω resistor. The reference cable uses a black/orange 22 AWG twisted pair. Prefer stranded 120 Ω CAN cable and strain relief. Keep twists close to each termination. Keep wiring away from moving mechanisms, sharp edges and motor power wiring.

The reference plugs match the shape of a 4.2 mm Mini-Fit Jr. two-circuit receptacle. Confirm keying, pitch and contact size on your hardware before crimping. Lippert also sells [terminated data harnesses](https://www.lippert.com/canbus-data-harness-10ft-331114) and an [end resistor plug](https://www.lippert.com/canbus-terminating-resistor-333041). The data harness carries two signals. **Neither conductor is a power or ground lead.**

| SK Pang J5 | Signal | Our pair | Lippert CAN plug | OEM harness color |
| --- | --- | --- | --- | --- |
| 1 | CAN Low | Orange | 2 | Red |
| 2 | CAN High | Black | 1 | Black |
| 3 | Ground | Empty | — | — |
| 4 | +12 V | Empty | — | — |

Use the printed H/L labels and molded cavity numbers. [Lippert's wiring diagram, page 29](https://manuals.plus/m/e055eebd73746957f28132d4b308b392e65067dc37911c01b38dcb0e4c0bf2c1.pdf#page=29) shows both CAN ports with the same pinout. On our vertically stacked cable plug with the latch at the top, the nearer cavity is pin 2 (orange) and the farther cavity is pin 1 (black). Confirm by cavity number or continuity to a known harness before applying power.

1. Crimp the two socket contacts with the correct die. Seat each until latched, tug-test and insulate the connections. Terminate the other end at J5 as shown above.
2. For each inter-controller jumper, connect **1 to 1 (black)** and **2 to 2 (orange)**. Either CAN port can face the receiver. Test both paths and check for shorts with the lead disconnected.
3. For a removable end plug, crimp two short stranded leads. Solder a **120 Ω, ¼ W** resistor between them. Insulate each joint and support the resistor with heat shrink. Check for approximately 120 Ω across the finished plug.

## 6. Terminate the two ends

```text
PMM COM1 ── J6  SK Pang  J5 ───── sofa ───── wardrobe ───── bedroom ── end plug
                 JP1 closed       in/out       in/out         in/out      120 Ω
                    120 Ω            two-wire twisted pair throughout
```

Run one continuous chain. No star splitter or intermediate terminators. With only the sofa connected, its spare port gets the end plug. As controllers are added, move that plug to the last free port. Physical order can differ. On a pre-existing network first identify both existing terminators and avoid adding a third.

On Rev B, JP1 switches R7 across CAN High and Low (sheet 1). With the board isolated and unpowered, verify one JP1 pad connects to H and the other measures about 120 Ω to L. If the footprint is empty and verified, fit a matching two-pin header and removable shunt. Keep the header pins electrically separate except for the shunt. Confirm with a meter before connecting the harness.

| Unpowered measurement across H and L | Expected |
| --- | --- |
| SK Pang alone, JP1 closed | About 120 Ω |
| End plug alone | About 120 Ω |
| Completed bus with both ends terminated | About 60 Ω |
| About 120 Ω on the assembled bus | Check for a missing end or broken pair |
| About 40 Ω on the assembled bus | Check for three parallel terminators |

If readings disagree, isolate each section before powering up. A 60 Ω reading alone cannot verify polarity. After power-up check for rising CAN error, missed frame or overrun counters.

## 7. Install the combined firmware

Keep the same receiver node name, secrets and API key. Back up the current YAML and OTA image. In ESPHome Builder use **one** package in place of the existing receiver YAML. Do not combine it with an older local CAN include. The receiver will reboot on installation. No injector flash or HA integration update is required.

For a first survey set the file below to `esphome/examples/pmm-can-capture.yaml` and omit the three MAC substitutions. Silent capture uses GPIO11 TX, GPIO12 RX and 250 kbit/s. It does not acknowledge frames. A lone controller can repeatedly retry an address claim. A network announcement or claim contains the six MAC bytes after the first two bytes of the eight-byte payload. Identify controllers individually by connecting them one at a time with the bus powered down between changes. Confirm unique MACs before using the ACK configuration.

For three verified 697096 controllers, substitute **your own** MACs below. The example values identify our installation. The ACK configuration participates in CAN error handling and issues read-only diagnostic queries. It never commands slide movement or clears faults.

```yaml
substitutions:
  plex_ref: v0.6.15
  sofa_mac: "00:00:00:11:11:2C"
  wardrobe_mac: "00:00:00:11:11:31"
  bedroom_mac: "00:00:00:11:11:F1"
packages:
  receiver:
    url: https://github.com/jfmoots/esphome_precision_plex_lin
    ref: v0.6.15
    refresh: 0s
    files:
      - esphome/examples/pmm-can-ack.yaml
```

Use `receiver-stable` for **both** refs if you want Builder to fetch the stable configuration and components on the next build. Fetching does not install firmware automatically. Compile locally with private secrets. Never publish a configured binary or credentials.

Verify all three drive states, addresses, voltages and fault record ages in HA. Expect 20 entities per slide with the ACK package. Allow about a minute of idle time for the first round of [health readings](lippert-capture.md#controller-health-on-the-slides-view). For [Precision Plex Workbench](workbench.md), the full example includes Slides. To upgrade an existing dashboard, replace its Slides entry or add the [Slides view](../dashboards/sofa-diagnostics-view.yaml) under the dashboard's existing `views` list and adapt entity IDs to your installation. The view uses Mushroom cards. Check LIN freshness and the separate wireless TP command path. A stopped drive cannot confirm an endpoint. No movement test is required for diagnosis.
