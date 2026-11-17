# FDC read/write engine (Phase 7)

> **Machine-generated.** Written by Claude Opus 5.5 (claude-opus-5-5), 14 November 2026.

This is the lowest levels of the near-real-time WD1770 emulation. It has three parts:
- **the engine** behind the 1770's read and write pins: flux in → bytes out, and bytes in → flux out, one byte at a time as the disc turns;
- **the sector layer** on top of it: ID fields and sectors, with their CRCs;
- **a test bench**: a stock Raspberry Pi Pico 2 (or Pico 2 W) acting as the drive of a stock Greaseweazle. `gw write` writes a disc image into it, and the Pico streams every sector it reads out of its serial ports.

There is no command logic yet; the 1770 model will sit on top. The design, and why it must be live rather than buffered, are in [DESIGN.md](DESIGN.md).

```
fdc_engine/
├── src/                      portable C unless marked
│   ├── fdc_read.c/.h         flux interval → PLL → cells → marks and bytes
│   ├── fdc_write.c/.h        byte → 16 cells, FM and MFM, marks
│   ├── fdc_sector.c/.h       marks and bytes → ID fields and sectors, CRC-CCITT
│   ├── fdc_stream.c/.h       lock-free ring between the cores; text stream format
│   ├── fdc_flux.pio          (RP2350) fdc_rd: RDATA timestamps; fdc_wr: cells → WDATA
│   └── fdc_hal.c/.h          (RP2350) state machines, FIFOs, WGATE, underrun/overrun
├── bench/                    fdc_bench firmware: Pico 2 as a Greaseweazle's drive
├── loopback/loopback.c       fdc_loopback firmware: Next FDC board, WDATA jumpered to RDATA
├── tools/capture.py          sector stream → .ssd/.dsd/.adf/.img, compared with the original
├── tests/
│   ├── fdcref.py             independent reference: encoder, formats with CRCs, drive model
│   ├── gen_patterns.py       tests/patterns/*.flux, encoder.vec
│   ├── gen_bench.py          tests/bench/: reference images and their "gw write" flux
│   ├── sim_pio.py            cycle-level simulation of the assembled PIO programs
│   ├── test_engine.c         every pattern through the C code; --emit prints the stream
│   ├── run_bench_test.sh     images → flux → stream → capture.py → images
│   └── run_tests.sh          all of the above
├── scripts/build.sh          both firmwares (Pico SDK) + all tests
├── CMakeLists.txt            fdc_engine library, fdc_loopback (Next FDC board)
└── .vscode/                  tasks: tests, build, flash, capture, serial monitor
```

## Using the engine and the sector layer

```c
fdc_rd_t rd;
fdc_sec_t sec;
uint32_t iv[16], items[FDC_RD_MAX_ITEMS];

fdc_rd_init(&rd, FDC_MFM, fdc_hal_tick_hz(), 250000);
fdc_sec_init(&sec, FDC_MFM);
fdc_hal_read_start(&hal);
for (;;)                                     /* real-time core loop */
{
	int n = fdc_hal_read(&hal, iv, 16);      /* poll at least every 32 us */

	for (int i = 0; i < n; i++)
	{
		int m = fdc_rd_flux(&rd, iv[i], items);

		for (int k = 0; k < m; k++)
		{
			if (fdc_sec_feed(&sec, items[k]) == FDC_SEC_DATA)
			{
				/* sec.id (C H R N, crc_ok), sec.data[sec.len], sec.data_crc_ok, sec.deleted */
			}
		}
	}
}
```

The sector layer:
- takes a data field as an ID's only if it starts within the 1770's window: 30 bytes (FM) or 43 bytes (MFM) after the ID;
- reads any size code up to 7 (16 KB);
- does not report the data field after a bad ID CRC;
- calls a field cut short by a mark an *abort*;
- needs `fdc_sec_reset()` after a step or side change.

To write, encode each byte as it is needed with `fdc_wr_byte()` or `fdc_wr_mark()` and pass it to `fdc_hal_write_put()`. Keep one or two words queued, like the 1770's data and shift registers, and end with `fdc_hal_write_stop()`. **Never let the FIFO run dry while writing:** the write machine would stall with WGATE asserted and erase.

## Bench: stock Greaseweazle + stock Pico 2

The Pico 2 takes the place of the drive. "gw write" writes real Greaseweazle flux, from any image it can write, including `.scp` captures of real discs. The Pico handles that flux like this:
- **core 1 (the real-time core):** reads the flux on the Greaseweazle's WDATA line with the engine, finds the sectors, and puts them in a ring; it takes no interrupts;
- **core 0:** streams the sectors out of USB and UART0 (921600 baud), and emulates what the Greaseweazle expects from a drive: INDEX pulses at 300 rpm from a PIO, TRK00 from counting STEP pulses, and write protect off.

A Pico 2 W works too: the bench uses no wireless pins and no on-board LED.

### Wiring

The Greaseweazle's outputs are open collector. Pull each one up to the Pico's 3V3 with 1 kΩ, which does the job of a drive's terminations, so a Pico input never sees more than 3.3 V.

The Pico drives the Greaseweazle's inputs through a **74LS07** (or 74HCT07) powered from the Pico's VBUS. This is what a drive does, and it is safe whether the Greaseweazle pulls its inputs up to 5 V or 3.3 V.

**Greaseweazle → Pico** (1 kΩ from each line to 3V3, pin 36):

| 34-way pin | Signal | Pico 2 pin |
|---|---|---|
| 22 | WDATA | GP2 (pin 4) |
| 24 | WGATE | GP3 (pin 5) |
| 20 | STEP | GP4 (pin 6) |
| 18 | DIR | GP5 (pin 7) |
| 32 | SIDE1 | GP6 (pin 9) |
| 10 | DS0 (status only) | GP7 (pin 10) |
| 16 | MOTOR (status only) | GP8 (pin 11) |

**Pico → 74LS07 → Greaseweazle** (74LS07 pin 14 to VBUS, pin 40; pin 7 to GND; 100 nF across them; tie unused inputs 11 and 13 to GND):

| Pico 2 pin | 74LS07 in → out | 34-way pin | Signal |
|---|---|---|---|
| GP10 (pin 14) | 1 → 2 | 8 | INDEX |
| GP11 (pin 15) | 3 → 4 | 26 | TRK00 |
| GP12 (pin 16) | 5 → 6 | 28 | WPT |
| GP13 (pin 17) | 9 → 8 | 30 | RDATA (for the write tests to come) |

**Other connections:**
- All odd 34-way pins go to Pico GND, so the two USB grounds meet through the cable.
- **Use a straight cable.** The bench ignores drive select, so `--drive 0`, `A` or `B` all work.
- GP0/GP1 carry UART0 (921600 baud, for a 3.3 V USB-serial adapter); USB carries the same stream.

### Running it

```bash
scripts/build.sh                             # or: cmake -S bench -B build-bench && cmake --build build-bench
picotool load -fx build-bench/fdc_bench.uf2  # Pico in BOOTSEL mode
tools/capture.py /dev/ttyACM0 --format dfs-ss --out got.ssd --compare sent.ssd
# then, in another terminal:
gw write --drive 0 --no-verify --format acorn.dfs.ss sent.ssd
```

`capture.py` sends the bench the right `mode` for the format (FM 125k or MFM 250k). It stops 8 s after the last sector, then reports what it found:
- good sectors, sectors with CRC errors, missing sectors, bad ID fields;
- whether the image is byte-for-byte identical to the original.

`--no-verify` is needed because the bench cannot be read back yet.

| `--format` | Image | `gw write --format` |
|---|---|---|
| `dfs-ss` | .ssd 80 track | `acorn.dfs.ss` |
| `dfs-ss40` | .ssd 40 track | `acorn.dfs.ss --tracks c=0-39` |
| `dfs-ds` | .dsd, track-interleaved (`--sequential` for side 0 then side 1) | `acorn.dfs.ds` |
| `adfs-640` | .adf / .adl | `acorn.adfs.640` |
| `dos-360` | .img | `ibm.360` |

Check the Greaseweazle format names against `gw write --help` on your version.

To decode real disc timings, `gw write` a `.scp` capture of a real disc instead of an image.

**Bench commands** (type them in a serial terminal):
- `mode fm|mfm <bit/s>` sets the encoding and rate to read;
- `rpm 300|360` sets the index rate;
- `wp 0|1` sets write protect;
- `stat` prints the counters: marks, IDs, sectors, CRC errors, orphans, aborts, lock losses, FIFO overruns, dropped records.

### Stream format

| Line | Meaning |
|---|---|
| `S <cyl> <head> <C> <H> <R> <N> <id ok> <data ok> <deleted> <data hex>` | a sector |
| `I <cyl> <head> <C> <H> <R> <N> 0` | an ID field with a bad CRC |
| `# ...` | status |

`<cyl>` is the physical cylinder (from counting steps) and `<head>` the physical side; C H R N come from the ID field.

## PC tests

```bash
tests/run_tests.sh          # needs python3 and cc; the PIO part also needs
                            # build/fdc_flux.pio.h (scripts/build.sh) or pioasm on PATH
```

Results on 14 Nov 2026: **58 of 58 tests pass, and the bench path passes end to end.**

| Group | What is checked |
|---|---|
| encoder | 1,040 vectors from the reference encoder (all bytes, both previous-bit states, all marks) |
| ring | 20,000 records of mixed sizes through the inter-core ring, wrapping, with drops when full |
| ideal | FM 125 and 150 kbit/s, MFM 250, 300 and 500 kbit/s, full tracks |
| drive | ±3% speed, 2% wobble over a revolution, 250 ns peak shift, 100 ns rms jitter, and all combined (doubled for FM) |
| data | 00, FF, E5, 4E, 6D B6 DB, A1, AA 55, FE, C7, F8 FB, with jitter and peak shift, FM and MFM |
| noise | spikes (1 in 500 pulses): no byte changed; 300 µs dropout: the rest of the track read exactly |
| splice | every data field rewritten "by another drive" (phase jump 0.37 or 0.5 cell, ±1.5–2% speed): every field read |
| sector | real layouts with real CRCs, checked line by line against the stream the bench sends (see below) |
| pio_loopback | cells → assembled `fdc_wr` → WDATA → RDATA → assembled `fdc_rd` → C engine, at MFM 250 and 300 and FM 125 |
| bench path | `gen_bench.py` → test_engine `--emit` → `capture.py` (see below) |

**Sector patterns:**
- DFS (FM 10×256) with a deleted sector, a data CRC error, and a bad ID CRC;
- ADFS L side 1 (MFM 16×256);
- DOS 360K with its index mark (9×512, R 1–9);
- 5×1024 (N=3);
- 16×128 (N=0);
- one 8192-byte sector at 500 kbit/s (N=6);
- five tracks on both sides, with gaps between.

**Bench path:**
- a whole 40-track DFS disc, double stepped: identical;
- DFS double sided: identical;
- ADFS cylinders 0, 1 and 79 on both sides: identical;
- DOS with one bad-CRC sector: reported, exit 1.

**Sweeps** (margins, not pass/fail):

| Impairment | Decodes cleanly up to |
|---|---|
| MFM random jitter | 200 ns rms on all 16 seeds (225 ns: 13 of 16) |
| FM random jitter | 450 ns rms |
| MFM speed error | ±14% |

**PIO simulation:**
- `fdc_wr`, at MFM 250 and 300 kbit/s and FM 125 kbit/s: every pulse is exactly where its cell says, 16 PIO cycles per cell and 4 cycles wide, with WGATE held throughout;
- `fdc_rd` timestamps every pulse within one 20 ns tick;
- an underrun stalls with WGATE held;
- the bench's INDEX program gives exactly 200 ms periods and 4 ms pulses.

### Pattern files

The test patterns are plain text, so anything can write one, including later a converter from Greaseweazle captures of real discs:

```
name sector_fm_dfs
kind test                 # or sweep (margin measurement)
encoding FM               # or MFM
rate 125000               # bit/s
tick_hz 50000000          # sample clock of the intervals
check stream              # strict, 'tail N', fields or stream
expect 10aa1 ...          # strict/tail: items from the first mark (data | clock<<8 | 0x10000 if mark)
field 10aa1 ...           # fields: one line per ID or data field
track 3 0                 # stream: physical cylinder and side from here on
flux 201 199 302 ...      # the intervals, in ticks
stream S 3 0 03 00 00 01 1 1 0 a5c3...   # stream: the lines the bench must send
```

## Hardware loopback (Next FDC board)

1. Fit a jumper on the 34-way drive header from **pin 22 (WDATA) to pin 30 (RDATA)**. Leave drives unplugged.
2. Run `scripts/build.sh`, then `picotool load -fx build/fdc_loopback.uf2`.
3. Watch J9 (115200 baud, 3.3 V adapter) or USB serial.

The firmware writes 16 MFM sectors and 10 FM sectors at four rates, reading them back at the same time. For each run it prints PASS or FAIL and the **measured** decode cost in CPU cycles per flux. For a Pico 2 instead, configure with `-DPICO_BOARD=pico2 -DLB_RDATA_PIN=2 -DLB_WDATA_PIN=3 -DLB_GPIO_BASE=0` and wire GPIO3 to GPIO2.

## Style

The C follows the house style: tabs (3 columns), Allman braces, braced `case` bodies, LF line endings. The Python follows PEP 8.
