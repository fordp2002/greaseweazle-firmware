# Greaseweazle Next FDC: Phase 8 Issue 1 (Review)

> **Machine-generated.** Written by Claude Opus 5.5 (claude-opus-5-5); rev 0.5 layout by Claude Opus 5.5 and Claude Fable 5.2 (claude-fable-5-2). Items marked (!) or ⚠ need checking before ordering.

**Rev 0.5 (16 Nov 2026): every part except the Next socket J6 and the five LEDs is on the back of the board** (the face away from the Next). The three buttons are now right-angle (side-push) switches at the board edges, pressed through flexure buttons in the case.

This folder holds the **schematic for review** and the **bus demonstration firmware** for the Phase 8 board. The board is an RP2350B that works both as a Greaseweazle and as a software-defined floppy disc controller on the ZX Spectrum Next expansion connector.

Design source: the project document `PHASE8_FEASIBILITY.md`, revision 6. It defines requirements R1–R6 and the section 6 pinout.

```
next-fdc/
├── gw_next_fdc/            KiCad 9 project
│   ├── gw_next_fdc.kicad_sch / .kicad_pro
│   ├── gw_next_fdc_schematic.pdf     review copy (A1)
│   ├── bom.csv                       grouped BOM (MPN; LCSC to follow)
│   ├── erc.rpt                       ERC: 0 errors, 0 warnings
│   ├── gw_next_fdc.kicad_pcb         4-layer board, routed (Freerouting)
│   ├── gw_next_fdc_placement.pdf     placement drawing, top
│   ├── gw_next_fdc_placement_underside.pdf   underside (mirrored)
│   ├── gw_next_fdc_F_Cu.pdf, _B_Cu.pdf   copper plots (top, underside mirrored)
│   └── drc.rpt                       DRC: 0 violations, 0 unconnected, schematic parity clean
├── tools/                  schematic generator (Python + kicad-cli)
│   ├── gen_sch.py          the design: parts, pinout, nets
│   ├── schgen.py, kisym.py shared with the Phase 6 generator
│   ├── make_sch.sh         regenerate + ERC + PDF/netlist/BOM
│   ├── place_pcb.py        trial placement (positions table)
│   ├── make_pcb.sh         build placement PCB + DRC + placement PDF
│   ├── stepbox.py          placeholder box STEP models for parts with no 3D model
│   ├── route.py            planes, plane fanout, Freerouting, pours, stitching
│   ├── make_route.sh       route + DRC + copper plots
│   ├── export_fab.sh       JLCPCB Gerbers, drill, BOM and CPL into fab/
│   ├── edac_key.py         keys EDAC's socket model at position 5
│   ├── gen_edac_fp.py      vertical edge socket footprint
│   └── make_3d.sh          STEP + GLB export and 3D renders
├── lib/                    project libraries: Next edge symbol, edge socket footprint
├── 3dmodels/               placeholder models (stepbox.py), keyed EDAC socket; maker/ = EDAC's STEP
├── 3d/                     STEP, GLB and rendered views
├── fab/                    JLCPCB quotation files (README_JLCPCB.md)
├── enclosure/              parametric FreeCAD case macro, previews (README.md)
├── demo/                   bus read/write demonstration (Pico SDK)
└── .vscode/                tasks: regenerate schematic, build enclosure, open in KiCad
```

## Schematic overview

| Block | Parts | Notes |
|---|---|---|
| Drive power | **None on the board (rev 0.2)** | The drives are powered at the far end of the ribbon, from an external brick with a drive power connector, as many 1980s systems did |
| Logic power (R3) | J4 USB-C; **U1 TPS2116 power mux**; **U2 TPS62203 3.3 V buck** (300 mA) | The mux selects the Next's edge +5 V (priority) or USB VBUS, and blocks back-feeding between them. Its status output goes to test point TP2 (it was on GPIO45 up to rev 0.3). Its priority-mode wiring needs checking against the data sheet (!) |
| Power senses | R6–R9 → GPIO43/44 (ADC) | Firmware arms the bus only when the Next's +5 V is present |
| MCU | RP2350B (U3), **A4 stepping or later (R1)** | Internal SMPS with L2 3.3 µH; 12 MHz crystal Y1. Values (!) |
| Memory | W25Q128JVS 16 MB flash (U4); **APS6404L 8 MB PSRAM, optional (U5, R4)** | PSRAM CS on GPIO47 (XIP_CS1n), 10k pull-up |
| Debug | SWD header J5, BOOTSEL SW1, RUN SW2 | Raspberry Pi Debug Probe |
| Debug serial (rev 0.4) | **J9 1×4 2.54 mm header: 1 0V, 2 RX, 3 TX, 4 3V3** | For real-time core debug. UART0 on GPIO45 (RX, function 2) and GPIO46 (TX, UART_AUX function 11). RX and TX are named from the board's side, so the adapter's TX goes to pin 2. **3.3 V logic only** (GPIO40–47 are not 5 V tolerant, R2): R36 1 kΩ and R37 330 Ω in series limit the current if a 5 V adapter is used by mistake. Firmware should enable the RX pull-up. Pin 4 is a 3.3 V output for other uses, through 0 Ω link R38 (remove it to disconnect). Budget about 100 mA, since the buck gives 300 mA |
| Next edge | J6 2×28 edge socket at right angles to the board, key at position 5 | **Wired directly to the RP2350B: no buffers and no series resistors (rev 0.3).** Pins Bn = upper side, An = lower side. +12 V (B22) is not connected. Socket part not yet chosen (!) |
| Drive outputs | 2 × SN74LS07 (U6, U7) | Open collector, 40 mA, as Phase 6. Powered from the board's +5 V (mux output) |
| Drive inputs | 1k pull-ups to **+3V3**, 0 R links | Nothing above 3.3 V reaches the RP2350B |
| Drive connectors | J7 34-way PC/Shugart; **J8 26-way Amstrad 3"** | J8 mapping n → n+6 (secarica.ro) is unverified, and READY is not on it (!) |
| Status (R6) | 3 × WS2812B-2020 on GPIO40; heartbeat LED GPIO41; MODE button GPIO42 | LED VDD = +5V. U8 74AHCT1G125 (now fitted) shifts the 3.3 V data up to 5 V levels |
| Buttons | **Alps SKRTLAE010 side-push (right-angle) tact switches** (LCSC C110293), at the board edges (rev 0.5) | Body 4.5 × 2.56 × 3.3 mm; the actuator stands 0.22 mm past the board edge. The footprint's keep-out under the actuator is honoured by a rule area in the layout |
| Test | TP2–TP5 (TPS2116 status, +3V3, GND, +5V_EDGE) | |

**Pinout check.** The RP2350B's QFN-80 package pins run GPIO0→47 in order round the chip. The host-bus group (GPIO0–24) and the drive group (GPIO25–39) therefore each sit on one contiguous side of the package. This resolves the ⚠ in section 6.2 of the study.

### Review checklist (before layout)

1. **RP2350 core supply.** Check L2, C11–C13, R10 and the decoupling against Raspberry Pi's *Hardware design with RP2350*.
2. **Crystal.** Check the load capacitors (C26/C27) and series resistor R11 against the ABM8 data sheet.
3. **Amstrad 3" drive.** Confirm the 26-way pinout and READY, and the 3" power pinout, from a +3 service manual or an original +3.
4. **Edge socket.** Choose an open-ended 2×28 0.1" vertical socket with a key at 5 (see *Next edge socket J6*), and check the pin 1 end on a Next.
5. **LCSC matching and JLCPCB BOM**, as done for Phase 6.

### Regenerating

```bash
cd hardware/next-fdc
KCLI=kicad-cli tools/make_sch.sh     # writes .kicad_sch, ERC, PDF, BOM
```

The `.kicad_sch` is generated, so edit `tools/gen_sch.py` rather than the schematic. Once layout starts, the schematic can be taken over by hand in KiCad.

## Placement (rev 0.5, parts on the back)

The board is **84 × 62 mm**, 4-layer. That is smaller than the MGT +D's 93 × 98 mm case. It is laid out like a ZX81 RAM pack: it stands upright behind the Next and plugs straight into the expansion connector.

**Sides.** The front faces the Next. Only two things are on it:
- the Next edge socket **J6**, along the bottom edge;
- the **five LEDs**: power D2, heartbeat D7, and the RGB LEDs D4–D6 (with the Mode/Bus/Drive labels).

Everything else is on the **back**: the RP2350B and its support parts, the power circuit, the 74LS07s, the connectors J4/J5/J7/J8/J9 and the switches. The front is then nearly flat, so the front shell of the case is thin.

| Where (seen from the front) | Contents |
|---|---|
| **Bottom edge** | Next edge socket J6 (front), wired directly to the RP2350B |
| **Top edge** (back) | 34-way PC/Shugart header J7 at the edge, and the **26-way 3" header J8 directly inboard of it, boxes touching**, offset so J8 pin n lines up with J7 pin n+6. Ribbons leave from the back, away from the Next. **MODE switch SW3** at the right-hand end of the edge |
| **Right edge** (back) | USB-C J4, **BOOTSEL switch SW1**, the TPS2116 power mux and TPS62203 buck. RGB LEDs on the front at the top right |
| **Left edge** (back) | **RUN switch SW2**, debug UART header J9, test points, SWD J5 (horizontal) |
| **Middle** (back) | RP2350B with flash, PSRAM, crystal and decoupling; the two 74LS07s and the input pull-ups between it and the drive headers |
| **Corners** | M3 holes H1–H4 for the case |

**The RP2350B area is rev 0.4's layout mirrored.** Seen from the back it is exactly the layout that routed cleanly before: the plane-fanout vias under the package, the 0.7 mm channel above the top capacitors and the 1 mm gap at C18/C19 are all kept. The left/right swap of the edges above follows from that mirroring. One part moved: **R13** (1 kΩ to the flash /CS for BOOTSEL) now sits beside the flash, so the long run to the switch hangs off the resistor rather than the QSPI chip select.

**Switches.** Right-angle Alps SKRTLAE010s, placed by script so their mounting pads sit 0.32 mm in from the edge and the actuator stands 0.22 mm past it. `place_pcb.py` checks each one's position and direction and adds a copper keep-out under its actuator.

**Through-hole parts on the back** (J5, J7, J8, J9) are soldered from the front. J6 on the front is soldered from the back.

**Still to check**
1. **Edge connector J6.** Vertical socket along the bottom edge; the board stands upright behind the Next. Check the slot height against a Next.
2. **Two ribbon plugs side by side.** J7's and J8's plugs and ribbons sit next to each other: check they fit together.
3. **Next clearances.** The board's height under the Next's rear, and its clearance from the HDMI and other rear ports.

```bash
KCLI=kicad-cli KPY=<KiCad python> tools/make_pcb.sh
```

## 3D model

`3d/` contains the assembled rev 0.5 board, for inspection.

| File | Use |
|---|---|
| `gw_next_fdc.step` | Mechanical CAD (FreeCAD, Fusion, etc.): check the fit behind the Next and design a case |
| `gw_next_fdc.glb` | Any glTF viewer: Windows 3D Viewer, Blender, or an online glTF viewer on a phone |
| `render_*.png` | Rendered views: top, underside, angled (`iso`, `iso_under`) and edge-on. **The rev 0.5 renders show the bare board only:** KiCad's renderer could not load 3D models where they were made. The STEP and GLB do include every part; rerun `tools/make_3d.sh` on a normal KiCad install for full renders |

Most parts use the official KiCad 3D models. Five parts have no library model, so they are **placeholder boxes** with the right outline and height (`tools/stepbox.py`, in `3dmodels/`):
- side-push switches SW1–SW3 (body and actuator; the actuator's height on the body is estimated)
- USB-C J4
- WS2812B-2020 LEDs D4–D6
- TPS2116 (SOT-583) U1
- 2016 inductor L2

The RP2350B's QFN-80 is shown as a scaled 0.4 mm QFN-64. The Next edge socket J6 is EDAC's model of the 395-056-520-201, keyed at position 5: a stand-in, as the real socket is open-ended (see *Next edge socket J6*).

```bash
KCLI=kicad-cli MODELS=/path/to/kicad-packages3D tools/make_3d.sh
```

## Routing

The board is **routed**: 4 layers, DRC clean (0 violations, 0 unconnected, schematic parity clean).

| Layer | Use |
|---|---|
| F.Cu | Signals, GND pour |
| In1.Cu | Solid GND plane |
| In2.Cu | Solid +3V3 plane |
| B.Cu | Signals, GND pour |

**Rules** (JLCPCB 4-layer standard):
- signals 0.127 mm track and clearance;
- +5V / VBUS 0.3 mm;
- +3V3, +1V1 and VREG_LX 0.25 mm;
- vias 0.45/0.2 mm for signals, 0.5–0.6 mm for power and ground.

There are about 1,290 track segments and 340 vias (rev 0.5), plus GND stitching vias on a 4 mm grid. Most signal routing is now on B.Cu, the component side.

`tools/route.py` does it in this order:
1. **Planes.** In1/In2 are marked as power layers, so Freerouting doesn't route signals on them. Through-hole ground pins connect solid to the pours.
2. **Plane fanout.** Every surface-mount GND/+3V3 pad gets a short stub and a via to its plane. Freerouting doesn't add plane vias itself. On the RP2350B's 0.4 mm pitch pins the vias go inwards, under the package, so they don't block the neighbouring pins. Its ground pins run onto the exposed pad.
3. **Hand-placed starts where Freerouting got stuck:**
   - the edge +5V, out of the socket's pin field (J6 3B);
   - the USB-C D+ and D- pairs, which interleave (B7 A6 A7 B6): D+ is joined round the outer ends of the pads, D- round the inner ends.
4. **Freerouting 1.9** (Specctra DSN/SES; it honours the pass limit, and runs under `xvfb-run`). With the same placement it gives the same result every time.
5. Clean up dangling stubs and vias, pour GND on both outer layers, add stitching vias and fill.

Getting a complete route in rev 0.4 needed two placement changes: the RP2350B's capacitors C18/C19 moved 1 mm out, and its top capacitors C14–C17 moved 0.7 mm up. That gives the bus signals room to escape. Rev 0.5 keeps both (mirrored onto the back), and **routed completely on the first run** with the same scripts. `route.py` keeps the switches' keep-out areas, and puts the USB pre-routes on whichever side J4 is on.

```bash
KCLI=kicad-cli KPY=<KiCad python> FREEROUTING=freerouting-1.9.0.jar tools/make_route.sh
```

Routing is a first pass for review. The board has not been checked for signal integrity; the USB pair is not length-matched (fine at full speed). Look at the copper plots before ordering (!).

## RP2350 design check

This compares the board with Raspberry Pi's *Hardware design with RP2350* (the Pico 2 / Minimal design). Distances are part centre to pin.

| Item | Raspberry Pi guide | This board | Verdict |
|---|---|---|---|
| Core regulator inductor L2 | Abracon AOTA-B201610S3R3-101-T, 3.3 µH, **fitted the right way round** (polarity dot); layout should copy the Pico 2's | That part (LCSC C42411119), but a generic 2016 footprint with no polarity mark, about 7.6 mm from VREG_LX | **Does not comply**: needs the Pico 2 layout and a dot on the footprint |
| VREG_VIN capacitor (C12) | 4.7 µF close to VREG_VIN | 4.7 µF, about 9.7 mm away | **Too far** |
| Regulator output (C11) | 4.7 µF | 4.7 µF, about 8 mm away | **Too far** |
| VREG_AVDD filter (R10, C13) | 33 Ω + 4.7 µF | 33 Ω + 4.7 µF, 8–13 mm away | Values OK, **too far** |
| VREG_PGND | Join GND so switching current returns straight to the PGND pin | Taken onto the exposed pad and GND planes | Acceptable, not as the reference |
| Decoupling | 100 nF per power pin, close to the pin; pins 68/69 may share one | 8 × IOVDD and 3 × DVDD caps, 6–11 mm away, through the planes. **C25 is shared by ADC_AVDD (59), USB_OTP_VDD (68) and QSPI_IOVDD (69)** | **Short of the guide**: ADC_AVDD needs its own cap; move caps closer |
| Crystal | ABM8-272-T3, 15 pF + 15 pF, 1 kΩ series | Same parts | Values comply. Traces 8–11 mm: **too long** (guide: short) |
| Flash | W25Q128JVSIQ, short QSPI traces | W25Q128JVSIQ, about 18 mm away | **Too far** |
| PSRAM (XIP_CS1n) | 10 kΩ pull-up | GPIO47, R12 10 kΩ | Complies |
| USB | 27 Ω series resistors **close to the chip**, 90 Ω differential | 27 Ω at the connector, about 28 mm from the chip; 0.127 mm tracks | Resistors in the wrong place; impedance not controlled (USB full speed should still work) |
| BOOTSEL / RUN | 1 kΩ to QSPI_SS + button; RUN button | Same (R13 1 kΩ, R14 10 kΩ pull-up) | Complies |
| Ground | Solid ground under the USB pair and around the regulator | 4-layer, solid GND plane on In1 | Better than the reference |
| Chip | RP2350B; A4 stepping wanted here for 5 V tolerance | LCSC C42415655. **Check that the stock is A4** | Check |

**Summary:** the component values follow the guide. The layout around the RP2350B does not: the core regulator, crystal, flash, USB resistors and decoupling sit too far away. Rework that area before ordering by copying the Pico 2 / Minimal layout around the chip. JLCPCB also offers a review of RP2350 board files with Raspberry Pi.

## Manufacturing (JLCPCB)

`tools/export_fab.sh` writes `fab/`:
- Gerbers and drill files;
- the JLCPCB BOM and CPL for the 83 surface-mount parts (all LCSC-matched): **78 on the bottom, 5 (the LEDs) on the top**;
- PDFs of every layer.

**Two-sided assembly.** Rev 0.5 needs JLCPCB to assemble both sides, which costs more than one side. If that matters, the five LEDs can be left off the order and hand-fitted (the WS2812B-2020s are small: a hot-air job). The CPL gives bottom-side rotations in JLCPCB's convention (180° − KiCad's angle); **check every part's rotation in JLCPCB's preview**.

`fab/README_JLCPCB.md` lists the order and assembly settings. The through-hole parts (J5–J9) are left for hand fitting.

## Enclosure (draft 3, rev 0.5 board)

`enclosure/next_fdc_enclosure.FCMacro` builds a **slim parametric two-part case** in FreeCAD, for printing in PLA or PETG. The main parameters are in its `Params` spreadsheet: `WallThickness` (2.0), `PCBThickness` (1.6) and `PCBClearance` (0.5).

- **Fit:** 2.0 mm in front of the board (header tails, LEDs) and 3.8 mm behind it (the 3.3 mm switches): 11.4 mm thick overall.
- **Connectors:** J6 stands **11.2 mm proud** of the front, to reach the edge connector inside the Next.
- **Split** at the PCB's back face, with a lip-and-rebate joint. Four M3 × 6 screws from the back clamp the board between bosses.
- **Front shell:** cone windows for the five LEDs, and the J6 opening.
- **Back shell:**
  - openings for the J7/J8 shrouds, and for Dupont housings on SWD J5 and debug UART J9;
  - USB-C opening in the right-hand wall;
  - **three flexure buttons** in the walls, one over each side-push switch. Each is a tab freed on three sides by 0.5 mm slots, thinned to 1.2 mm from outside, with a nub on its inside 0.1 mm clear of the switch actuator.
- **Checking:** both shells were built from the macro and checked against the rev 0.5 board's full 3D model (488,000 points): no clashes, each shell one solid, no overlap between them.

See `enclosure/README.md` for parameters, printing and the checks needed before printing.

**On hold (13 Nov 2026).** On a ZX81 RAM pack, all of the bus connector's plastic stands proud of the case moulding. Draft 3 still has J6's lowest 4.0 mm inside the front shell. No further enclosure changes until real measurements are taken (see *Review notes* in `enclosure/README.md`).

## Next edge socket J6

The board **stands upright behind the Next**, ZX81 RAM pack style. J6 is a 2×28 0.1" card edge socket mounted **at right angles to the board** (straight through-hole tails, 0.2" between rows), along the bottom edge, with its mouth facing the computer. The drive headers on the underside then face away from the Next, so the ribbons leave from the back.

**Part: still to choose.** The Spectrum / Next socket is **open-ended**. The 3D model is EDAC's **395-056-520-201**, which is close (2×28, 0.1", vertical, 15.24 mm tall) but has closed ends. Whatever part is chosen needs a **polarising key at position 5**, with contacts 5A/5B removed.

| Item | File | Notes |
|---|---|---|
| Footprint | `lib/next_fdc.pretty/EDAC_395-056-520_Vertical_Key5` | Made by `tools/gen_edac_fp.py` (run with KiCad's Python). Bottom edge at y = 0; card slot 5.0 mm in from it. Row A (upper side of the Next's edge) is the row further from the edge. 1.0 mm holes, none at position 5 |
| Maker's model | `3dmodels/maker/395-056-520-201.STEP` | EDAC's STEP, as downloaded |
| Keyed model | `3dmodels/EDAC_395-056-520-201_ZX.step` | Made by `tools/edac_key.py`: removes position 5's two contacts and fills the card slot there with a key |
| Symbol | `lib/next_fdc.kicad_sym`, `ZX_Next_Edge` | Pin numbers and names follow the Next's own pinout (ProjectSPECCY "Sinclair Next Edge Connector"). Drawn from Alvaro Alea's [8bits_kicad_libraries](https://github.com/alvaroalea/8bits_kicad_libraries) `ZX_Spectrum_Connector_GENERIC` (commit 85035b7), whose repository states no licence |

**Pin letters.** As on the Next: **An = upper (component) side, Bn = lower side**, positions 1–28, key slot at 5. So D7 is 3A, +5V is 3B and the unregulated +9V (4B, not connected) sits next to it.

**Height.** The card slot is 5.0 mm above the board's bottom edge. The Next's edge connector height above the desk decides whether the board stands on the desk or hangs from the connector (!).

## Demo firmware (`demo/`)

The demo shows a **byte written to and read back from** the RP2350B over the Next edge connector. It uses the MGT +D port numbers:

| Z80 | Effect |
|---|---|
| `OUT 243,n` (&F3) | Written into a latch (the WD1772 sector register on the +D) |
| `IN 243` | Reads the latch back |
| `IN 235` (&EB) | Number of writes seen, mod 256 |
| `IN 251` (&FB) | Signature 165 (&A5) |

### How it works

- **Reads use no CPU.** PIO0 SM0 waits for /IORQ+/RD. It then builds a pointer from a table base in Y plus the 10 address pins (A0–A7, A12, A13). DMA fetches the 16-bit table entry into the TX FIFO, and the state machine drives D0–D7 (if entry bit 8 is set) until /RD rises.
- **Writes are captured by PIO0 SM1.** It snapshots GPIO0–17 (data and address) and pushes the snapshot to the CPU. `main.c` updates the table and logs the write on USB serial.
- **The bus stays high impedance** until the Next's +5 V is sensed and /RESET is high, and is released again if either disappears (section 10 of the study).
- **Debug serial.** stdio goes to USB CDC and also to the J9 debug UART (UART0, GPIO45 RX / GPIO46 TX, 115200 8N1, 3.3 V). The board header `boards/gw_next_fdc.h` makes it the default UART. `main.c` enables the RX pull-up.
- **Status LEDs.** The RGB chain is driven by PIO1 SM2, with GPIOBASE 16 so it can reach GPIO40:

  | LED | Meaning |
  |---|---|
  | Mode | Blue = waiting for the Next; green = bus armed |
  | Bus | Flashes white on a demo write, amber on any other write |

### Build, simulate, flash

```bash
cd hardware/next-fdc/demo
export PICO_SDK_PATH=~/pico/pico-sdk
scripts/build.sh            # builds, then runs the PIO cycle simulation
scripts/flash.sh            # picotool over USB (or --swd with a Debug Probe)
```

The VS Code tasks and launch configurations in `demo/.vscode` do the same. They include SWD debugging with Cortex-Debug and OpenOCD.

**PIO cycle simulation (`tests/sim_zxbus.py`).** This runs the **assembled** PIO code, taken from `build/zxbus.pio.h`, against modelled Z80 I/O cycles and the DMA lookup. At 150 MHz:

```
PASS OUT &F3,n / IN &F3 round trip for n = 0..255
PASS data driven 180 ns after /IORQ+/RD (window ~650 ns at 3.5 MHz)
PASS IN &FB (signature) = &A5
PASS IN &F3 with A12=A13=1 decoded
PASS IN &FE (not claimed) left undriven
PASS interrupt acknowledge ignored
PASS no bus contention
```

The DMA hop time in the model is an estimate. Confirm it with a logic analyser on the real board (step 1 of the plan).

### On the Next

1. Plug the board into the Next; it powers itself from the edge +5 V.
2. Enable the expansion bus, and pass ports &EB, &F3 and &FB to the edge connector (NextRegs &80, &86–&89: see the Next manual).
3. Type in `zx/bustest.bas.txt`.

Expected output:

```
Signature: 165 (expect 165)
OUT 243,123 -> IN 243 = 123
PASS: 256 bytes written and read back
Writes seen (mod 256): 1
```

The writes counter wraps every 256 writes: 1 + 256 writes leaves 1.

## Code style

New C code follows the house style: tabs (3 columns), Allman braces, a braced block for each `case`, and LF line endings.
