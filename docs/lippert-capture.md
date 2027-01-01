# Lippert 697096 slide diagnostics

Start with the [hardware and package guide](pmm-receiver.md). The [ACK example](../esphome/examples/pmm-can-ack.yaml) tracks three MACs and publishes 21 sensors. Replace all three MAC substitutions. Use a dedicated bus with diagnostic source 0xA0 free. The [survey example](../esphome/examples/pmm-can-capture.yaml) is silent. Both retain LIN receive-only mode.

The notes below describe commissioning in stages. The current ACK profile performs fault inventory and voltage reads automatically while idle. The manually invoked PID survey and motor PID checks remain specific to the sofa at 0x27. The CAN firmware does not clear faults or drive slides.

## Staging

Keep the checkout layout and supply the existing receiver secrets through
ESPHome. Build with `esphome compile esphome/examples/pmm-can-capture.yaml`.
Do not start a second device with the same node name. Save the LIN-only
OTA image before deployment. An OTA installation briefly interrupts telemetry
while the receiver reboots. Schedule it while the slides are stationary.
For rollback install the original receiver image.

## First connection

1. Record the LIN-only baseline (about 500 valid frames per five seconds
   on this coach) and check Workbench freshness. Verify LIN again after
   deployment before attaching CAN.
2. Use only the two CAN data conductors. The [board schematic](https://cdn.shopify.com/s/files/1/0563/2029/5107/files/ESP32S3_CAN_LIN_rev_B.pdf?v=1756994346)
   shows J5-1 low and J5-2 high. Leave J5-3 and J5-4 disconnected. Verify
   common DC ground and termination with power removed before connecting.
   The two-terminator bus should measure about 60 ohms across H/L.
3. Start ESPHome logs and filter for `lippert_can` and `pmm`. Capture
   startup and idle with the controller stationary. GPIO11 TX, GPIO12 RX,
   classic CAN, 250 kbit/s is the initial hypothesis. No application frames
   are sent. Silent mode does not acknowledge. With only one broadcaster,
   missing ACKs can cause retries. Keep this test brief and stop on faults.
4. Only after validating the bit rate, a separate build with
   `acknowledge: true` allows hardware ACKs and error signaling on an
   isolated two-node test bus. The released ACK profile also polls for faults and voltage. It sends no slide commands.
   No frames in silent mode alone does not establish that polling is needed.

## Reading results

Every five seconds check frames, elapsed milliseconds, queue depth,
cumulative missed frames, FIFO overruns, bus errors and untracked frames.
A nonzero untracked count means the 64 distinct ID/type slots filled.
Samples show the latest payload, device processing time in milliseconds,
frame format, ID, DLC, count and cumulative payload changes. RTR denotes
a remote request. Intermediate values may be coalesced. This survey cannot
reconstruct every packet or determine slide position by itself.

The queue holds 128 frames. Each loop checks a 250 microsecond drain budget
between frames and reads at most 16 without waiting. Formatting and logging
are outside this budget, limited to ten samples per second plus summaries.
Compare the LIN count, checksum errors and HA freshness throughout.
Stop testing if LIN degrades, CAN errors rise or a controller faults.

## First 697096 capture, 2027-01-01

On the Rev C receiver at 250 kbit/s, listen-only repeatedly received
standard ID 0x000 with 27 13 00 00 00 11 11 2C (about 1852 frames/s).
With acknowledge enabled the controller settled at six standard frames
per second without any application transmissions. Seven IDs were counted
including startup. These six repeated at idle, each about once per second.

| ID | Data (hex) | Tentative IDS-CAN interpretation |
| --- | --- | --- |
| 027 | 02 13 00 00 00 11 11 2C | Network |
| 127 | 00 00 00 00 | Circuit ID |
| 227 | 00 50 27 21 00 00 01 00 | Device ID |
| 327 | C0 FF FF FF 00 00 | Device status |
| 627 | 00 | Product status |
| 727 | 00 02 B8 43 FF FF 00 00 | Time, changing each second |

Interpretations follow the [IDS-CAN notes](https://github.com/andrewcfitz/esphome-onecontrol/blob/b3dc0b1/IDS-CAN.md).
Address 0x27 was observed on this controller. Do not assume the same
address for other units. The three FF bytes are unverified. No movement,
position percentage, current or fault interpretation was tested.
The original ACK build used the example with acknowledge set to true.
The base pmm-lin-rx.yaml remains LIN-only.

## Sofa travel test, 2027-01-01

HA commanded one retract and return through the LIN injector. The operator
confirmed both endpoints. The first observed 0x327 samples at each change
are listed in receiver uptime milliseconds.

| ms | Payload | Observation |
| ---: | --- | --- |
| 256422 | C0 FF FF FF 00 00 | Extended, idle |
| 258754 | C2 FF FF FF 00 00 | Retracting |
| 284117 | C0 FF FF FF 00 00 | Retracted, idle |
| 299861 | C3 FF FF FF 00 00 | Extending |
| 326418 | C0 FF FF FF 00 00 | Extended, idle |

These are controller status intervals (25.363 s and 26.557 s), not measured
mechanical travel times. The controller returned to idle before HA stopped
holding the timed command. C0 alone cannot establish an endpoint. No
percentage or motor current was observed in this status payload.

## Sofa inventory, 2027-01-01

The [opt-in ACK configuration](../esphome/examples/pmm-can-ack.yaml)
adds the encrypted API action `discover_sofa_pids`. It never starts on
boot. Only use on a dedicated bus with unused source A0. It requests
the PID list (0x10) from idle address 27 hex, product 80, device type 33.
The inventory action never sends parameter requests or commands.
Pages are spaced at least 250 ms apart with a 30 second start cooldown.
The first page's first entry is the count and a reserved byte.

Two independent reads returned identical pages 0 through 15 with
[31 advertised parameters](sofa-697096-pids.csv). All have the read flag.
The names are mapped from the [IDS definitions](https://github.com/manos/OneControl-RV-C-Protocol/blob/6449737ad2b46786412511a9bc9e3cfad1c5a1ea/tools/decompile/decompiled/IDS_Core_CAN/assembly_0080/assembly_0080_Sharp.decompiled.cs).
Neither 167–168 nor 412–419 appears. No absolute slide feedback
is established by this inventory. Other controllers may differ.

## Sofa motor reads, 2027-01-01

The ACK configuration adds an on-demand action, `read_sofa_motor_pids`.
With the sofa stationary it sends individual two-byte PID reads (0x11)
only for the fixed list below. It does not write values, request a session
or move a slide. Battery voltage brackets the test as a positive control.
Both tests returned the same seven explicit UNKNOWN_ID responses. The
initial parser timed out on error frames, but the raw capture showed the
replies. The second build decoded them directly.

| PID | Meaning | First test response (hex) |
| --- | --- | --- |
| 43 | Battery voltage, 13.404 V | 00 2B 0D 67 7D |
| 167 | Motor 1 amps | 00 00 00 A7 04 |
| 168 | Motor 2 amps | 00 00 00 A8 04 |
| 412 | Motor 1 position | 00 00 01 9C 04 |
| 413 | Motor 2 position | 00 00 01 9D 04 |
| 414 | Motor 1 distance | 00 00 01 9E 04 |
| 415 | Motor 2 distance | 00 00 01 9F 04 |
| 416 | Motor 2 uncorrected distance | 00 00 01 A0 04 |

Distance was a candidate for encoder counts. No raw count PID was identified.

## Stored diagnostics on the sofa controller

The ACK build exposes read_sofa_dtcs. It verifies the sofa MAC, idle
status and identity. The count request is 0x31 with exactly one zero byte.
Only 0x30 with a two-byte page index follows. No clear action exists.
Status bit 7 means active. Nonzero status means stored. The low seven
bits are a power-cycle counter, not a timestamp or an occurrence count.

Two reads on 2027-01-01 returned the same 19 slots across ten pages.
Five had nonzero status, none active. Network status remained 02.

| DTC | Status hex | IDS name |
| --- | --- | --- |
| 1370 | 09 | HALL_EFFECT_1_SIGNAL_FAULT |
| 1374 | 09 | HALL_EFFECT_2_SIGNAL_FAULT |
| 1419 | 07 | MOTOR_OUTPUT_1_SHORT |
| 1430 | 12 | MOTOR_OUTPUT_2_SHORT |
| 1587 | 07 | MOTOR_SOFTSTOPS_NOT_CONFIGURED |

[IDS code names](https://github.com/manos/OneControl-RV-C-Protocol/blob/6449737ad2b46786412511a9bc9e3cfad1c5a1ea/tools/decompile/decompiled/IDS_Core_CAN/assembly_0080/assembly_0080_Sharp.decompiled.cs#L3782)

## Live sofa diagnostics

The ACK example now publishes seven ESPHome sensors for the
[Slides view](../dashboards/sofa-diagnostics-view.yaml). The example uses this
coach's HA entity IDs. The normal LIN-only example is unchanged. The deployed
ESPHome Builder config includes sofa_can/diagnostics.inc with a local copy
of the CAN component and continues to track receiver-stable for LIN.

The receiver matches the sofa MAC in the network announcement and checks
product and device type, with a three-second freshness limit and duplicate
address-change guard. Confirm MAC uniqueness when adding controllers. Only
the sofa is mapped. The legacy manual PID experiments are for address 27 hex.
Automatic reads require an idle sofa. Voltage uses PID 43 at 30-second
intervals. Fault inventory refreshes after connection, on a change in fault
flags or every five minutes while idle. The dashboard shows the last complete
list with its age. No clear function is provided.

Drive duration uses observed transitions from stopped to driving to stopped.
An interrupted status stream invalidates the current measurement. This
indicates controller output only. No physical travel or endpoint sensor was
added. This view does not issue commands or modify cover estimates.

## Second controller observed, 2027-01-01

The newly connected wardrobe unit (identified by installation order) announced
MAC 00:00:00:11:11:31 at address 0x06. Observed network 0x006
0213000000111131, identity 0x206 0050062100000100, drive 0x306
C0FFFFFF0000. Stored diagnostic flag set, active flag clear. The sofa
continued at 0x27. Neither unit reported a distinct function name. This
observation does not verify motion direction or read wardrobe DTCs.

## Wardrobe and sofa diagnostics

The ACK configuration and [Slides view](../dashboards/sofa-diagnostics-view.yaml)
now support both controllers. Each has separate drive, voltage, address,
last drive interval, live fault flags, last complete records and age.
The wardrobe uses MAC 00:00:00:11:11:31, observed at address 06 hex.
Both readers follow the address seen in network announcements, require
a fresh identity and idle status, and serialize inventory reads. Manual
read_wardrobe_dtcs uses the same guards and 30-second cooldown.
No slide commands or fault clearing are exposed by the diagnostics.

Wardrobe inventory on 2027-01-01 showed 19 entries with only 1587
(MOTOR_SOFTSTOPS_NOT_CONFIGURED) stored, status 0x0C. Its power-cycle
counter was 12. No active fault was reported. This historical record does
not establish the present calibration. Wardrobe direction labels follow
the sofa mapping and still need physical confirmation.

## Bedroom diagnostics

The bedroom slide joined at 0x5C with MAC 00:00:00:11:11:F1.
The initial three-controller ACK build published seven entities per
slide. Read-only DTC requests are serialized and bound to each MAC.
The bedroom uses the existing HA bed_slide_in and bed_slide_out signals.
The bedroom extension below matched the sofa mapping. Bedroom
retraction was not tested.

Two complete reads on 2027-01-01 matched across all 19 entries. None
was active. Stored DTCs and power-cycle counters were 1587 (3), 1370
and 1374 (11 each), 1419 and 1430 (14 each). Network flags remained
02 after reading. These counters do not date or establish the cause
of the recorded faults.

## Controller health on the Slides view

Each slide uses the device status byte for the output latch (bit 5), forward permission
(bit 7), and reverse permission (bit 6). These are controller flags. They do not
confirm physical clearance, travel direction, or an endpoint. Offline slides show
unavailable values. Stored DTCs can remain present while the output latch is clear.

The ACK profile uses the existing five-second refresh callback per slide, with
identity, idle, conflict and diagnostic guards. It requests one PID per eligible
callback, keeping battery voltage on the existing 30-second schedule. Additional
reads rotate through these IDs. Each PID request has exactly two bytes, the
big-endian ID alone. Polling pauses for DTC reads. A full rotation normally takes
about a minute. Extra readings expire after 150 seconds or on loss of connectivity.

| PID | Workbench reading | Representation |
| --- | --- | --- |
| 119 | Controller uptime | Milliseconds converted to seconds |
| 44 | Regulator voltage | Unsigned value divided by 65536 |
| 13, 14 | CAN transmit and receive overflows | Controller counters, separate from ESP32 bus errors |
| 154 | Firmware build | Six bytes of date/time, year relative to 2000 |
| 158 | PCB assembly part | Hexadecimal, padded to 12 digits |
| 184, 210, 260 | In-motion, ignition, parking brake behavior | Raw configuration values, not live interlock states |

There is no control for changing these values or clearing a fault.

## Bedroom extension with simultaneous LIN and CAN capture

One HA extension from the closed estimate used a 29.0 s full-open timer and
zero padding. The bedroom controller was last in the CAN chain. This was
the installed development receiver, before the 017.1 source release.

| Signal | Observation |
| --- | --- |
| Bedroom device status, CAN 0x35C | C0 → C3 → C0, 26.36 s of drive as measured by the receiver |
| LIN PID32 bedroom out | Receiver uptime 544379 to 572864 ms, 28.485 s asserted |
| LIN PID5E | 19 logged 54 00 hold frames after the receiver published Stopped |
| HA state changes | CAN Stopped preceded LIN out off by 1.735 s and cover open by 1.738 s |

The configured timer exceeded the observed drive interval by 2.64 s. This is
not the post-stop hold duration because the timer, drive and LIN status start
at different times. The receiver log spans about 1.65 s from the Stopped
publication to the last logged hold. Log batching limits timestamp accuracy.
These are repeated bus frames, not separate HA service calls.

Over a 26.84 s moving window, the PMM receiver and wireless TP board each
counted 2,391 valid LIN frames. The PMM receiver saw 444–446 frames per five
seconds in steady motion compared with about 501 at idle. Its 74.925 s
measurement contained 7,182 valid frames, no CRC errors, no unknown packets
and no snapshot sequence gaps. CAN missed and overrun counts stayed at zero.
The cumulative bus error counter remained at 11 across the move.

No independent endpoint switch or position measurement was available. A
drive stop can also occur before full extension. Do not use it alone to
declare an endpoint. This test left timing and control behavior unchanged.
