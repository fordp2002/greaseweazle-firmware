# Greaseweazle: Firmware

*Device firmware for accessing a floppy drive at the raw flux level.*

![CI Badge][ci-badge]
![Downloads Badge][downloads-badge]
![Version Badge][version-badge]

This repository contains the Greaseweazle device firmware and its binary
releases. Find the tools repository [here][tools].

### This fork: logical mode

This fork (`fordp2002/greaseweazle-firmware`) adds **logical mode** to the
firmware for every board (F1, F7, V4/V4.1). New commands decode sectors on
the Greaseweazle itself and return only the sector data over USB:

* **READ FM Track** and **READ FM Sector**: FM single density, e.g. Acorn
  DFS (branch `logical-mode`)
* **READ MFM Track** and **READ MFM Sector**: MFM double density, e.g.
  Acorn ADFS (branch `logical-mfm`)

A sector cache answers repeated requests on the same track without waiting
for the disc. All existing commands are unchanged, and stock host tools
work as normal. See [docs/LOGICAL_MODE.md](docs/LOGICAL_MODE.md) for the
protocol, building and flashing, and the tests
(`make -C tests/logical test`). [py8dis](https://github.com/fordp2002/py8dis)
uses logical mode from its DFS GUI.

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
