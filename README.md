# Greaseweazle: Firmware

*Device firmware for accessing a floppy drive at the raw flux level.*

![CI Badge][ci-badge]
![Downloads Badge][downloads-badge]
![Version Badge][version-badge]

This repository contains the Greaseweazle device firmware and its binary
releases. Find the tools repository [here][tools].

### This fork: Greaseweazle Logical

This branch (`gw-next` of `fordp2002/greaseweazle-firmware`) holds
**Greaseweazle Logical 2.15**, based on Greaseweazle firmware 1.8. It adds
sector-level access to a floppy drive, for programs such as emulators that
want to use a real disc live. It is a hobby project, separate from the
official firmware, and no hardware is sold.

It takes Greaseweazle in a different direction, and replaces nothing. The
existing commands behave as before, and the stock host tools work unchanged.
Flux mode is still the way to image, preserve and analyse discs, and the only
way to handle copy-protected and other non-standard ones.

**Logical mode** runs on existing Greaseweazles (F1, F7, V4/V4.1) as a
firmware update, and on the RP2350. The device decodes and encodes the
sectors itself:

* **Read Track**, **Read Sector**: return sector data, with a status for each
  sector
* **Write Track**: writes a whole formatted track from a list of sectors
* **Read Sectors**, **Write Sectors**: the same, for a format named from a
  table generated from the host tools' disk definitions. Writing is whole
  tracks only
* **Probe Drive**, **Detect Gotek**: what is connected, and is it safe to
  treat as a Gotek? Probe Drive also measures how long a real drive's
  spindle speed takes to settle after a seek, and writes wait that long

It works with properly formatted discs: FM, MFM, from 2.14 Commodore 1541
GCR (with its four speed zones), and from 2.15 the Apple II's 6-and-2 (DOS
3.3, ProDOS) and 5-and-3 (DOS 3.1, 3.2) GCR. Other encodings are defined in
the protocol and answered "not implemented".

**FDC mode** needs an RP2350. A WD1770-style controller in software, on the
second core, reads and writes single sectors and leaves the rest of the track
alone. From 2.14 it has a Commodore 1541 peer too, which rewrites single GCR
sectors as a 1541 does, and from 2.15 an Apple II peer, which does the same
as Apple DOS does. It only listens to the drive, except during an FDC
write.

**The RP2350 port** is for the Greaseweazle Next, a development board.

| | Tested |
|---|---|
| V4.1 and RP2350 | On a Gotek, with our modified [FlashFloppy][ff] |
| F1 and F7 | Built, not run |
| Real 3.5 inch drive | Reading works. Writing has barely been tested: **don't write to discs you care about** |
| FDC mode writes on a real disc | **Don't.** One sector was tried three times: twice it came out unreadable, once only just readable. The drive had not warmed up, so the cause isn't settled. Separately, one sector was once written late on the Gotek; the firmware now guards against that, but the cause isn't known |

Documents: the [protocol](docs/LOGICAL_MODE.md), a
[guide to writing discs](docs/WRITING_GUIDE.md), the
[format table](tools/presets/presets.md) and the
[FDC engine](hardware/next-fdc/fdc_engine/DESIGN.md).

To build, run `make` for the F1, F7 and V4 boards, or
`scripts/rp2350/build.sh --board next` for the RP2350 (Pico SDK needed).
`make -C tests/logical test` runs the logical mode tests on the PC.

The [`logical-tools`][tools-branch] branch adds a disc image tool with a
window, the hardware test suite and more documents. Much of this fork's code
and text was written with Claude, an AI assistant.

[ff]: https://github.com/fordp2002/flashfloppy/tree/background-writes
[tools-branch]: https://github.com/fordp2002/greaseweazle-firmware/tree/logical-tools

### [Purchase a Greaseweazle][rmb]
### [Download the Greaseweazle software][Downloads]
### [Read the Greaseweazle Wiki](https://github.com/keirf/greaseweazle/wiki)

### Redistribution

Greaseweazle source code, and all binary releases, are freely redistributable
in any form. Please see the [license](COPYING).

[tools]: https://github.com/keirf/greaseweazle
[rmb]: https://github.com/keirf/greaseweazle/wiki/Purchase-a-Greaseweazle
[Downloads]: https://github.com/keirf/greaseweazle/wiki/Download-Host-Tools

[ci-badge]: https://github.com/keirf/greaseweazle-firmware/workflows/CI/badge.svg
[downloads-badge]: https://img.shields.io/github/downloads/keirf/greaseweazle-firmware/total
[version-badge]: https://img.shields.io/github/v/release/keirf/greaseweazle-firmware
