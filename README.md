# Greaseweazle: Firmware

*Device firmware for accessing a floppy drive at the raw flux level.*

![CI Badge][ci-badge]
![Downloads Badge][downloads-badge]
![Version Badge][version-badge]

This repository contains the Greaseweazle device firmware and its binary
releases. Find the tools repository [here][tools].

### This fork: logical mode

This fork (`fordp2002/greaseweazle-firmware`) adds **logical mode** to the
firmware for every board (F1, F7, V4/V4.1). Four commands work with sectors
on the Greaseweazle itself, with the encoding as a parameter:

* **Read Track** and **Read Sector**: decode sectors and return only their
  data over USB
* **Write Track**: write a whole formatted track from a list of sectors
* **Write Sector**: reserved (answers "not implemented")

FM (e.g. Acorn DFS) is implemented on branch `logical-v2-fm`, and MFM (e.g.
Acorn ADFS, PC 360K) as well on `logical-v2-mfm`. Further encodings (Apple
II, Commodore, Amiga and others) are defined in the protocol and answered
"not implemented". Any sector size the USB buffer allows can be used. A
sector cache answers repeated reads of the same track without waiting for
the disc. All existing commands are unchanged, and stock host tools work as
normal. See [docs/LOGICAL_MODE.md](docs/LOGICAL_MODE.md) for the protocol,
building and flashing, and the tests (`make -C tests/logical test`).
[py8dis](https://github.com/fordp2002/py8dis) uses logical mode from its DFS
GUI.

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
