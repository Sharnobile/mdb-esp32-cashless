# MDB ESP32-S3 Cashless Module

Custom PCB adding cashless payment and telemetry to vending machines via the **MDB (Multi-Drop Bus)** protocol. Built around an **ESP32-S3-WROOM-1U** module with external antenna. Designed in KiCad 10.

Target platform: any vending machine equipped with an MDB bus. Backend (Supabase + MQTT + Nuxt, Dockerized) is out of scope for this repo.

Base reference: [lucienkerl/mdb-esp32-cashless](https://github.com/lucienkerl/mdb-esp32-cashless).

![MDB ESP32-S3-WROOM-1U board — top (3D render)](mdb_slave_esp32s3-wroom-1u.png)
![MDB ESP32-S3-WROOM-1U board — bottom (3D render)](mdb_slave_esp32s3-wroom-1u_back.png)

**Order the PCB:** [PCBWay shared project](https://www.pcbway.com/project/shareproject/MDB_Slave_ESP32_S3_WROOM_1U_4_layer_cashless_telemetry_board_for_vending_mac_cb2e3ef8.html)

## Status

- Schematic: complete — ERC has 4 minor housekeeping items left (floating power symbols / an
  unconnected test pad, no real connectivity impact)
- PCB layout: routed, 4-layer board, 149.8 × 38.5 mm — schematic and PCB are in sync (all
  references renumbered and re-synced in rev1.4, including the previously-orphaned 1-Wire
  pull-up R4)
- Revision: **1.5** (power input redesigned for the full MDB voltage range: U8, L1, C6, C8, C9, C20, C21, D6, D7, F2, R23, R24; C19 removed; VBUS bleed resistor R30 added; relays now off while the ESP32 boots, revision strap on GPIO38; terminal and USB protection added: D8–D12, R31–R35, F3, F4, U9; relay outputs redesigned for 230 V mains: K2/K3, Q2/Q3, U11 boost, isolation slots, U3/U4/R15/R19/R27/R29 removed; second regulator footprint U10 as an alternative to U8). Passes the KiCad checks, **not yet built or tested on hardware**
- Rev 1.4.1 boards (U8 = AP63201, 32 V maximum; C6 rated 10 V) must not be connected to a 34 V MDB supply
- Gerbers in `gerber_to_order/` (JLCPCB, PCBWay) reflect the current board
- Orderable as a [PCBWay shared project](https://www.pcbway.com/project/shareproject/MDB_Slave_ESP32_S3_WROOM_1U_4_layer_cashless_telemetry_board_for_vending_mac_cb2e3ef8.html)

## Overview

The board sits between the vending machine's MDB bus and a cashless payment terminal / telemetry stack. It reads and drives the machine's MDB peripherals, exposes auxiliary sensor and actuator interfaces (1-Wire, I2C, relays, custom digital inputs), and connects to WiFi for backend communication.

Key design decisions:

- **ESP32-S3-WROOM-1U-N16R2** module (16MB flash / 2MB PSRAM) with external u.FL antenna, chosen over a bare ESP32-S3 die because vending machine enclosures are often metal and block internal WiFi.
- **4-layer PCB**, for a dedicated ground/power plane structure and better EMI control around the switching regulator and MDB interface.
- All field connectors placed at the board edge for easy wiring and to fit inside a 3D-printed enclosure.
- Physical separation between the MDB (isolated, high-voltage) side and the logic side, matching the optocoupler isolation barrier in the schematic.

## Functional blocks

**MCU — U1**
ESP32-S3-WROOM-1U-N16R2, with EN/BOOT reset circuit (buttons B1/B2, pull-ups R1/R2/R10, decoupling C1–C3). Onboard WS2812B-compatible RGB status LED (LED1, driven by GPIO21).

**Power**
- Supply range: designed for the MDB supply, 20 V minimum, 34 V nominal, 42.5 V maximum, 45 V exceptional peak. The net is called `+5V` in the schematic for historical reasons: it carries the MDB voltage (test pad H6, marked VIN)
- F2: 60 V PTC resettable fuse (1812L050/60MR, 0.5 A hold) on the incoming MDB-side supply
- D7: SMAJ45A TVS diode after F2, for short transients (it does not protect against a sustained overvoltage)
- U8: LMR51625XFDDCR synchronous buck converter (4.3–60 V input, 2.5 A, 400 kHz), output 3.3 V set by R23 (31.6 kΩ, top) / R24 (10 kΩ, bottom). Same pinout and footprint as the AP63201WU-7 of rev 1.4.1, which is limited to 32 V. Drop-in alternatives: LMR51625XDDCR, LMR51635XFDDCR, LMR51635XDDCR (same pins, same parts around them); the 1.1 MHz "Y" versions are not suitable above about 40 V (minimum on-time)
- C6/C20 (2×2.2 µF 100 V) and C21 (100 nF 100 V) input, C7 (100 nF bootstrap), C8/C9 (2×47 µF 10 V) output, L1 (10 µH, 3.5 A saturation, FXL0530)
- **U10: alternative to U8, never fit both.** LMR38020SDDAR (4.2–80 V, 2 A, a different and more common chip) has its own footprint and parts: L3, C22–C25, R36 (68 kΩ, 400 kHz), R37/R38 (30 kΩ/13 kΩ, 3.3 V). By default these are marked DNP. To use it, fit the U10 group and leave out U8, C7, L1, R23 and R24; C6, C8, C9, C20 and C21 stay
- Switching loop (U8–L1–output) kept as compact as possible — primary EMI concern

**USB-C — USBC1**
USB 2.0 receptacle for programming/debug, with D6 Schottky diode (60 V, it blocks the MDB voltage) against VBUS backfeed and R21/R22 CC pull-downs. R30 (4.7 kΩ) bleeds off D6's reverse leakage while USB is unplugged; without it VBUS and C10 (10 V) could drift up towards the MDB voltage. U9 (USBLC6-2SC6) protects D+, D− and VBUS against electrostatic discharge.

**MDB interface — H1**
2×3 connector. Galvanically isolated via U5/U6 (TLP785 optocouplers, DIP-4) on TX (GPIO4) and RX (GPIO5), with D2/D3 and associated pull-up/series resistors. F1 is the PTC resettable fuse on the incoming MDB-side supply.

**Relay outputs — P8, P9** *(added rev1.3)*
Two SPDT relays (K2, K3 — Omron G5Q-14-EU DC5, 5 V coil), each output exposed as a 3-pin NC/COM/NO screw terminal. The coils run from about 4.7 V made from +3V3 by U11 (MT3608 boost, L4, D13, C27/C28, R39/R40). Each coil is driven low-side by an AO3400A MOSFET (Q2/Q3) with a 1N4148WS flyback diode (D3/D5). The relay itself is the isolation barrier, so there is no optocoupler any more:
- P8: Relay #1 — K2 / Q2, driven from GPIO1
- P9: Relay #2 — K3 / Q3, driven from GPIO2

Contact rating (rev 1.5, resistive load, 250 V AC maximum): **NO 10 A, NC 3 A** (relay datasheet). Same-pin alternatives: G5Q-1-EU DC5 (not sealed) and G5Q-14 DC5 (standard series, lower approved endurance at 10 A).

Isolation (rev 1.5): at least 8.0 mm between mains copper and every low-voltage copper on all four layers, measured on the board file, plus a 1 mm slot under each relay; between the two relays: 4.6 mm through air, and a 1.2 mm slot that makes the path along the surface at least 5.5 mm. The relay is specified for 4 kV coil to contacts, reinforced insulation at 250 V. The contact copper is on all four layers, calculated (IPC-2221) for 10 A at about 20 °C rise at its narrowest point.

⚠️ **Mains safety.** The distances and currents above are calculated, the board is not certified and has not been tested. Before connecting 230 V:
- have the wiring done and checked by someone qualified, with the power off
- protect each circuit with its own fuse or breaker, 10 A at most (3 A for NC). F2 does not protect the relay contacts
- one relay on mains and the other on 24 V is possible: the distances between them are chosen for reinforced insulation at 250 V (overvoltage category II, pollution degree 2). Keep the two cables apart up to the terminals, mains wires double insulated, no loose strand, and never mix mains and low voltage on the same relay
- direct current: 5 A maximum at 30 V DC on NO (3 A on NC), with a flyback diode on a motor or coil
- motors, compressors and transformers draw several times their nominal current at start: use an external contactor for those, and a snubber or varistor on inductive loads
- the terminals, the relay pins under the board and the solder side are live: closed enclosure only, protective earth wired outside the board. The 3D-printed case of this repository has vents above the relays and was not designed for mains
- **never connect 230 V to a board up to rev 1.4.1** (contacts only 2.1 mm from GND, relay without reinforced insulation; about 4–5 A, low voltage only)

Drive logic (rev 1.5 on): GPIO high = relay energized; GPIO low **or floating** (power-up, reset, boot) = relay off, held by R26/R28 (10 kΩ).

⚠️ Up to rev 1.4.1 the logic was inverted (GPIO low or floating = energized), so those relays pull in briefly at every boot. The firmware tells the two apart at boot by the revision straps (below). A 1.5 board needs a firmware that knows them: an older one keeps both relays energized.

**1-Wire buses — P4, P5, P6**
Two 1-Wire interfaces plus a spare/parallel header, each with a pull-up resistor:
- P6: bus #1 (GPIO15)
- P5: bus #2 (GPIO16)
- P4: spare header on bus #1 (GPIO15)

Rev 1.5: 100 Ω in series (R34, R35) and a BAT54S clamp to GND/+3V3 (D11, D12) between the terminals and the ESP32. This handles electrostatic discharge and short glitches, not a supply voltage wired to the data pin by mistake.

**Custom digital inputs — P1, P2, P3**
Three screw-terminal inputs with pull-up resistors: P1 (GPIO6), P2 (GPIO17), P3 (GPIO18).

Rev 1.5: 4.7 kΩ in series (R31–R33) and a BAT54S clamp to GND/+3V3 (D8–D10) between the terminal and the ESP32. By calculation an input survives 24 V wired to it by mistake (about 4 mA, 0.09 W in the resistor), but not the MDB voltage.

**3.3 V on the terminals** *(rev 1.5)*
Pin 2 of the input and 1-Wire terminals goes through resettable fuses, 0.1 A hold / 0.3 A trip: F4 for P1 and P2, F3 for P3–P6. Everything connected to one group must stay below 0.1 A in total (less in a hot machine). A short on a terminal trips the fuse; the board may restart once at that moment. J1, J2 (LTE add-on) and J3 stay directly on +3V3.

**I2C — J3**
JST XH 1×4 connector with pull-ups, SCL on GPIO11, SDA on GPIO10.

**Debug / programming**
- J1: UART debug header (1×6) — EN, TXD, RXD, IO0, GND, +3V3
- J2: JTAG header (1×6) — MTMS, MTDI, MTDO, MTCk, GND, +3V3

**Other**
- TH1: NTC thermistor input (GPIO7)
- BUZZER1: buzzer, driven by GPIO12 through Q1
- H2–H5: mounting holes
- H6–H10: test/probe pads (H8 taps the WS2812B LED1 data-out, H10 the buzzer driver)
- GPIO3: reserved for firmware-based PCB/board detection
- GPIO35–38: PCB revision straps, open or tied straight to GND (no parts), read once at boot with the internal pull-ups. Grounded = 1; GPIO38 is bit 0, GPIO37 bit 1, GPIO36 bit 2, GPIO35 bit 3. Never use them as outputs.
  - code 0 (all open): up to rev 1.4.1
  - code 1 (GPIO38 grounded): rev 1.5
  - codes 2–15: free for later revisions — ground the pins and add a row to `BOARD_REVS` in `mdb-slave-esp32s3/main/board_rev.h`

## Connectors summary

| Ref | Function | Type |
|---|---|---|
| USBC1 | USB-C (program/debug) | USB2.0 16P receptacle |
| J1 | UART debug | 1×6 pin header |
| J2 | JTAG | 1×6 pin header |
| J3 | I2C | 1×4 JST XH |
| P1, P2, P3 | Custom digital inputs (×3) | 3-pin screw terminal, 5.08mm |
| P4, P5, P6 | 1-Wire buses (bus #1 spare, bus #2, bus #1) | 3-pin screw terminal, 5.08mm |
| P8 | Relay #1 output (COM/NO/NC) | 3-pin screw terminal, 5.08mm |
| P9 | Relay #2 output (COM/NO/NC) | 3-pin screw terminal, 5.08mm |
| H1 | MDB bus | 2×3 connector, isolated |

## Repository structure

```
mdb_slave_esp32s3-wroom-1u/
├── mdb_slave_esp32s3-wroom-1u.kicad_pro   KiCad project
├── mdb_slave_esp32s3-wroom-1u.kicad_sch   Schematic
├── mdb_slave_esp32s3-wroom-1u.kicad_pcb   PCB layout (routed, rev 1.5)
├── LICENSE                                CERN-OHL-S v2
├── gerber_to_order/                       Fabrication Gerbers per vendor (JLCPCB, PCBWay) — versioned
├── bom/ibom.html                          Interactive BOM (InteractiveHtmlBom export) — versioned
└── production/                            BOM, CPL, netlist (generated locally, not versioned)
```

The `.kicad_pro` / `.kicad_sch` / `.kicad_pcb` files, this README, `LICENSE`, `gerber_to_order/`,
and `bom/ibom.html` are version-controlled — see `.gitignore`.

## Browsing the board without KiCad

Open `bom/ibom.html` in any browser for an interactive BOM: it highlights each component on the
PCB (top/bottom view) when selected, lists references/values/footprints, and supports search and
filtering — useful for assembly checks or reviewing the design without installing KiCad.

## Tools

- KiCad 10.0.4
- JLCPCB / PCBWay for fabrication, assembly, and component sourcing

## License

[CERN-OHL-S v2](https://choosealicense.com/licenses/cern-ohl-s-2.0/) — see `LICENSE`.
