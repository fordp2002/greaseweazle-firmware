# Greaseweazle Next FDC: breadboard iteration 1

> **Machine generated** by Claude Opus 5.5 (claude-opus-5-5), 16 November 2026. Items marked (!) need checking against the module before wiring.

This is a breadboard build for testing the first RP2350 code, well before any PCBs are ordered. Iteration 1 has only four parts:

- a **Pimoroni Pico LiPo 2 XL W** (RP2350B, 16 MB flash, 8 MB PSRAM);
- a **34-way floppy interface** on the breadboard, using the same circuit as the Next FDC board;
- the **debug serial port**;
- a **Raspberry Pi Debug Probe**.

There is no Next bus, RS232, LED chain or button.

| File | What |
|---|---|
| `gw_bb/gw_bb_schematic.pdf` | Schematic (A3) |
| `gw_bb/gw_bb.kicad_sch` | KiCad 9 schematic. ERC: 0 errors, 0 warnings |
| `bom.csv` | Bill of materials (buying list) |
| `gw_bb/bom_kicad.csv` | BOM exported from the schematic |
| `lib/breadboard.kicad_sym` | Symbols for the module and the Debug Probe |
| `tools/` | `make_sch.sh` regenerates everything (`gen_lib.py`, `gen_sch.py`; uses `../next-fdc/tools/schgen.py`) |

## Pin choice

**Wireless pins.** The module's RM2 wireless chip uses **GP23, GP24, GP25 and GP29**, so the Next FDC board's drive pins (GPIO25–39) can't be used here. The breadboard puts the same 15 signals, **in the same order**, on **GP6–GP20**. The pairs that PIO needs adjacent stay adjacent:
- RDATA and INDEX;
- WDATA and WGATE (side-set);
- STEP and DIR.

The firmware only changes its pin base: PIO `GPIOBASE` becomes 0, and the drive group starts at 6 instead of 25.

**Pico-compatible pins only.** Every pin used is on the module's 40 Pico-compatible pins at the USB end. The XL's extra 20 pins are not used, so the wiring does not depend on their layout.

| Signal | GPIO | Module pin (Pico numbering) | Via | 34-way pin |
|---|---|---|---|---|
| RDATA | GP6 | 9 | R4 1k to +3V3 | 30 |
| INDEX | GP7 | 10 | R1 1k to +3V3 | 8 |
| WDATA | GP8 | 11 | U2 pin 3 → 4 | 22 |
| WGATE | GP9 | 12 | U2 pin 5 → 6 | 24 |
| TRK00 | GP10 | 14 | R2 1k to +3V3 | 26 |
| WPT | GP11 | 15 | R3 1k to +3V3 | 28 |
| DSKCHG / READY | GP12 | 16 | R5 1k to +3V3 | 34 |
| STEP | GP13 | 17 | U2 pin 1 → 2 | 20 |
| DIR | GP14 | 19 | U1 pin 13 → 12 | 18 |
| SIDE1 | GP15 | 20 | U2 pin 9 → 8 | 32 |
| DENSEL | GP16 | 21 | U1 pin 1 → 2 | 2 |
| DRVSA | GP17 | 22 | U1 pin 9 → 8 | 14 |
| DRVSB | GP18 | 24 | U1 pin 5 → 6 | 12 |
| MOTEA | GP19 | 25 | U1 pin 3 → 4 | 10 |
| MOTEB | GP20 | 26 | U1 pin 11 → 10 | 16 |
| Debug TX (UART0) | GP0 | 1 | → Debug Probe U port, yellow (probe RX) | — |
| Debug RX (UART0) | GP1 | 2 | ← Debug Probe U port, orange (probe TX) | — |
| +5V (VBUS) (!) | — | 40 | U1/U2 pin 14, C1–C3 | — |
| +3V3 | — | 36 | R1–R5 | — |
| GND | — | 3, 8, 13, … | U1/U2 pin 7, all odd 34-way pins, probe black wires | odd pins |

**Spare gates:** U2 inputs 11 and 13 go to GND. 34-way pins 4 and 6 are not connected.

**Debug Probe:**
- **SWD:** plug the JST-SH to JST-SH cable from the probe's **D** port straight into the module's 3-pin debug connector.
- **UART:** use the JST-SH to 0.1" male cable on the **U** port. Connect the black wire (GND) first.
- **Serial settings:** UART0 at 115200 8N1, 3.3 V, the same as J9 on the PCB. The real-time core is always debugged here (P7-D40).

## Firmware notes

- **Board header:** `-DPICO_BOARD=pimoroni_pico_lipo2xl_w` (in recent Pico SDKs).
  - Its default UART is GP32/GP33, on the SP/CE connector. Override it with `-DPICO_DEFAULT_UART_TX_PIN=0 -DPICO_DEFAULT_UART_RX_PIN=1`.
  - Leave the wireless driver out of the build so GP23–25 and GP29 stay idle.
- **Loopback test without a drive** (`fdc_engine/loopback`):
  1. Jumper J1 **pin 22 (WDATA) to pin 30 (RDATA)**.
  2. Configure with `-DLB_RDATA_PIN=6 -DLB_WDATA_PIN=8 -DLB_GPIO_BASE=0`.
- **PSRAM** (GP47, internal) is there for bus-trace buffers later, as on the PCB.

## Power

- **Module:** powered from USB-C.
- **74LS07s:** take +5 V from **VBUS (pin 40)**, which is live only while USB-C is plugged in. That is the normal way to work here. **Fit no LiPo battery.**
- **Drive:** powered by its own supply, as on the PCB (P7-D15). Its ground meets the breadboard's through the ribbon's odd pins.

Nothing above 3.3 V reaches the RP2350B:
- **Signals to the drive** (open-collector 74LS07 outputs) can be pulled up by a drive that is powered while the module is off, and stay safe.
- **Signals from the drive** are pulled up only to the module's own 3V3.

## Checks before wiring (!)

1. **VBUS on pin 40, 3V3 on pin 36, RUN on pin 30, 3V3_EN on pin 37.** The breadboard follows the standard Pico pinout, which Pimoroni say the XL keeps at its USB end. Wire by the silk labels.
2. **GP4/GP5 (Qw/ST):** not used here. Leave the Qw/ST connector empty.
3. **Breadboard fit:** the module is 77 mm long and about 21 mm wide. Give it its own breadboard and check how many holes it leaves free on each side.

## Bill of materials

| # | Ref | Qty | Part | Notes |
|---|---|---|---|---|
| 1 | A1 | 1 | Pimoroni Pico LiPo 2 XL W (PIM776) | Headers not included |
| 2 | (A1) | 2 | 1×30 male header, 2.54 mm | Or cut from 40-way strips |
| 3 | A2 | 1 | Raspberry Pi Debug Probe | Comes with JST-SH cables (SWD and UART) |
| 4 | U1, U2 | 2 | TI SN74LS07N (DIP-14) | Open collector, 40 mA; SN7407N also works |
| 5 | R1–R5 | 5 | 1 kΩ ¼ W axial | Pull-ups to +3V3 |
| 6 | C1, C2 | 2 | 100 nF ceramic, 5.08 mm pitch | One per 74LS07 |
| 7 | C3 | 1 | 10 µF electrolytic, ≥ 16 V | +5V rail |
| 8 | J1 | 1 | 34-way (2×17) IDC breakout for breadboard | Any 34-pin IDC adapter |
| 9 | — | 1 | 34-way floppy ribbon cable | PC type; after the twist = drive A |
| 10 | — | 2 | 830-point breadboard | One for the module |
| 11 | — | 1 | Male–male jumper wires (about 40) | |
| 12 | — | 1 | USB-C cable | Module power and USB |
| 13 | — | 1 | Micro-USB cable | Debug Probe |
| 14 | — | 1 | External drive power supply with drive lead | +5 V (+12 V for 5.25") |
| 15 | — | 1 | 3.5" or 5.25" PC/Shugart drive | |

## Sources

- [Pimoroni Pico LiPo 2 XL W](https://shop.pimoroni.com/products/pimoroni-pico-lipo-2-xl-w): GP30 = BOOT, GP43 = battery sense, GP47 = PSRAM CS.
- [pimoroni/pico-lipo](https://github.com/pimoroni/pico-lipo), `boards/pimoroni_pico_lipo2xl_w`: RM2 wireless on GP23, GP24, GP25 and GP29; SP/CE on GP32–36; default UART GP32/33.
- [Raspberry Pi Debug Probe documentation](https://raspberrypi.com/documentation/microcontrollers/debug-probe.html): cable colours and connections.
