# Near-real-time FDC emulation: the disc read/write engine

> **Machine-generated.** Written by Claude Opus 5.5 (claude-opus-5-5), 14 November 2026; revised the same evening for the sector layer and the Greaseweazle bench. Phase 7 (Greaseweazle Pico FDC). Companion to `WD1770_REGISTER_LEVEL.md`.

## 1. Requirement

The board must be a **substitute for a real WD1770**, so it has to behave like one in time as well as in function. The only acceptable design is **very near real time**: data reaches the host at the disc's own pace, as the head passes over it, and data from the host goes onto the disc as the host supplies it.

Anything that buffers whole tracks and replays them afterwards is ruled out. Such designs:
- get rotational timing wrong;
- answer before the disc has turned;
- rewrite whole tracks behind the host's back.

## 2. Two ways to do it, and the choice

| | Track buffer (Gotek style) | Live stream (a real controller) |
|---|---|---|
| Read | Read a whole track into RAM after each seek; serve sectors against a virtual rotation timer | Decode the flux as it passes the head; each byte is ready when the real 1770's would be |
| Write | Change the buffer; rewrite the whole track a revolution later | Splice the new field in at the right byte, cell by cell, as the host sends it |
| Timing | Simulated | Real, by construction: real index, real rotation, real gaps |
| Unknown or odd formats | Lost on the first write (the track is rewritten from what was decoded) | Untouched: only the field the host writes is changed |
| Errors | Simulated | Arise naturally (CRC, record not found, lost data) |

**Choice: the live stream.** A track cache may be added later for speed, but only as an optimisation that never changes what the host sees.

## 3. Architecture

```
 host bus ── PIO0 bus responder ──┐
                                  │  real-time core (core 1)
                       1770 model: registers, commands, DRQ/INTRQ,
                       step/settle timing                       ◄── later
                                  │
                       fdc_sector.c: ID fields, sectors, CRC    (done)
                                  │
                       ┌──────────┴──────────┐
                       │ this engine         │
                       │ fdc_read.c  reader  │  flux interval → PLL → cells
                       │                     │  → marks and bytes
                       │ fdc_write.c encoder │  byte → 16 cells
                       └──────────┬──────────┘
                                  │  FIFOs, polled (fdc_hal.c)
                       PIO1: fdc_rd (RDATA timestamps)
                             fdc_wr (one cell per 16 PIO cycles → WDATA, WGATE)
                                  │
                               drive

 other core (core 0): USB, Greaseweazle protocol, LEDs, logging (J9 UART)
```

The core split (real-time core plus the rest) is what makes the deadlines safe. The real-time core does nothing but the bus, the 1770 model and this engine; nothing else can delay it.

**Which core is the real-time one.** The Pico SDK's USB stdio and default timer services must belong to core 0. So the real-time work runs on **core 1**, which then takes no interrupts at all, and core 0 keeps USB and the rest. The bench firmware already works this way.

**Sector layer** (`fdc_sector.c`, done). It turns marks and bytes into ID fields and sectors, as the 1770 sees them:
- CRC-CCITT over the marks and the field. In MFM it starts from the value after three A1s, because the reader can miss the first A1 while it locks;
- a data field belongs to an ID only if its mark comes within 30 bytes (FM) or 43 bytes (MFM) of that ID;
- deleted marks are recognised;
- any size code up to 7 is read;
- a mark arriving inside a field aborts that field.

The 1770 model will use this layer for Read Sector and Read Address, and to time Write Sector's splice.

**Streaming** (`fdc_stream.c`). The real-time core copies each sector record into a lock-free single-producer, single-consumer ring and carries on. Core 0 formats the records as text and writes them out. A slow serial port can therefore never delay the decode: if the ring is full, records are dropped and counted.

## 4. Read path

1. **PIO `fdc_rd`** (the Phase 5 `gw_capture` program, unchanged) timestamps each falling edge of RDATA at 50 MHz (20 ns), into an 8-deep RX FIFO. It never blocks.
2. **The real-time core polls the FIFO** (no DMA, no interrupt) and turns timestamps into intervals.
3. **Digital PLL** (`fdc_rd_flux`). Each interval is turned into cells: zero or more 0 cells, then a 1. Phase and frequency are then corrected:
   - frequency gain 1/64, phase gain 0.4;
   - the period is held within ±12.5% of nominal;
   - an interval shorter than half a cell (a noise spike) is merged into the next one;
   - an interval longer than 64 cells (a dropout) resets the PLL.
4. **Framing.** The last 16 cells are compared with the address marks after every cell:
   - MFM: A1 with its missing clock (4489);
   - FM: FE, FB, FA, F9, F8 with clock C7, or FC with D7.

   A mark sets the byte boundary. After that, every 16th cell completes a byte, returned with its clock byte and a mark flag. The MFM C2 index mark (5224) is not looked for, as on the 1770: it also appears, out of step, in a gap of 4E bytes. The tests found this.

**Latency.**
- A byte is complete when the next flux after its last cell arrives: at most one flux interval (8 µs at either density).
- Add the poll time (well under 1 µs).
- The real 1770 also hands over a byte only after it has been shifted in, so the host sees much the same timing.

**Deadline.**
- The RX FIFO holds 8 pulses: at least 32 µs of MFM.
- The real-time loop must poll at least that often. `fdc_hal_read()` flags an overrun if it ever finds the FIFO full.

**Cost.**
- About 200 CPU cycles per flux in the worst case, judged by counting the compiled Cortex-M33 code. The shortest flux interval is 600 cycles at 150 MHz.
- The loopback firmware measures the real figure with the M33 cycle counter.

## 5. Write path

1. The 1770 model hands each byte to `fdc_wr_byte()` or `fdc_wr_mark()`:
   - MFM: the clock rule, with the previous data bit remembered;
   - FM: clock FF, or C7/D7 for marks.
   - MFM A1 and C2 marks get their missing clocks.
   - The 1770's F5/F6/F7 Write Track codes map onto these calls, and CRC bytes are written as ordinary bytes.
2. Each 16-cell word goes to the TX FIFO of **PIO `fdc_wr`**. It writes **one cell every 16 PIO cycles**, with the clock divider set to 32 × the data rate. A 1 cell is a WDATA pulse a quarter of a cell long (0.5 µs MFM DD, 1 µs FM SD). WGATE is asserted throughout.
3. `fdc_hal_write_stop()` waits for the last cell to finish, then releases WGATE.

**Buffering and Lost Data.**
- The FIFO can hold 8 bytes, but the real 1770 holds only 1 or 2: the data register and the shift register.
- To behave the same, the model should keep only one or two words queued. When the next word is due and the host has not supplied a byte, the model writes 00 and sets Lost Data, exactly as the chip does.
- Running the FIFO dry must never happen. The machine would stall with WGATE asserted and no pulses, erasing a strip of disc. The simulation shows this, and `fdc_hal_write_underrun()` reports it.

**Splicing a sector (Write Sector).**
- The reader finds the ID field, and the model checks it and its CRC.
- The model then counts bytes as they arrive from the reader: 11 (FM) or 22 (MFM) after the ID CRC, as the 1770 does.
- At that byte boundary it starts the write machine with the sync bytes, data mark, data and CRC already being encoded.
- The write clock is the RP2350's, not locked to the old data, which is exactly how a real 1770 behaves. The gap and sync bytes absorb the splice, and the tests check that the reader relocks after one.

**Write Track (format)** is the same stream from index pulse to index pulse.

**Not in the engine** (they belong to the 1770 model above it):
- CRC generation and checking;
- ID compare;
- gap and sync generation;
- step, settle and index timing;
- write precompensation (the 1770's WPRE). The PIO program can take a precomp shift later: an early or late pulse by one PIO cycle (125 ns MFM DD).

## 6. Testing without hardware, then with it

| Level | What | Tool |
|---|---|---|
| 1. Reference model | An independent Python encoder and track builder (bit by bit, no tables), and a drive model: speed error, rotational wobble, peak shift, Gaussian jitter, noise spikes, dropouts, write splices, all quantised to the 50 MHz sample clock | `tests/fdcref.py` |
| 2. Test patterns | 210 `.flux` files (about 2.2 M flux intervals; 3 of them written by level 4) with the expected marks and bytes, plus 1,040 encoder vectors | `tests/gen_patterns.py` |
| 3. C engine on the PC | Every pattern through `fdc_rd_flux()` one interval at a time, exactly as on the core; encoder against the vectors | `tests/test_engine.c` |
| 4. PIO, cycle by cycle | The **assembled** programs: cells → `fdc_wr` (fractional divider modelled) → WDATA, checked pulse by pulse; then looped back as RDATA → `fdc_rd` at 150 MHz → timestamps → level 3 | `tests/sim_pio.py` |
| 4b. Sector layer and stream | Real layouts with real CRCs from the reference (DFS, ADFS, DOS with its index mark, N = 0, 3 and 6, deleted data, CRC errors, bad ID), checked line by line against the text the bench sends; and the ring between the cores | `tests/test_engine.c` |
| 4c. Bench path on the PC | Reference images → the flux `gw write` would produce, track by track, with the bench's physical cylinder and side → the C engine → the stream → `tools/capture.py` → images, compared byte for byte | `tests/run_bench_test.sh` |
| 5a. **Greaseweazle bench** | A stock Pico 2 (or 2 W) wired as a stock Greaseweazle's drive (a 74LS07 and seven 1 kΩ pull-ups). `gw write` writes any image, or a `.scp` capture of a real disc, into it; the Pico reads every sector on its real-time core and streams them out; `capture.py` rebuilds and compares the image | `bench/` firmware, `tools/capture.py` |
| 5b. Hardware loopback | On the board, a jumper from WDATA (34-way pin 22) to RDATA (pin 30); one core writes 16 MFM or 10 FM sectors while reading and decoding them back, at 250 and 300 kbit/s MFM and 125 and 150 kbit/s FM, and times the decode | `loopback/` firmware |
| 6. Real drives | Next step: write with the engine, read back with a Greaseweazle (and the reverse) | — |

### Results (PC, 14 Nov 2026)

**58 of 58 tests pass**, and the bench path passes end to end:
- a whole 40-track DFS disc, written double stepped, comes back identical;
- DFS double sided, ADFS L and DOS 360K tracks come back identical;
- a planted data CRC error is reported.

The earlier 49 tests (before the sector layer) are:
- the encoder, 1,040 vectors;
- ideal tracks at 125, 150, 250, 300 and 500 kbit/s;
- ±3% speed;
- 2% wobble over a whole revolution;
- 250 ns peak shift (500 ns FM);
- 100 ns rms jitter (200 ns FM);
- all of these combined;
- ten hard data patterns each for FM and MFM;
- noise spikes, with no byte changed;
- a 300 µs dropout, recovered at the next mark;
- write splices;
- three PIO loopbacks.

The PIO simulation confirms:
- the bench's INDEX generator gives exactly 200 ms periods and 4 ms pulses;
- exactly 16 PIO cycles per cell;
- 4-cycle pulses;
- WGATE held throughout;
- every pulse timestamped within one 20 ns tick.

**Margins (sweeps):**

| Impairment | Decodes cleanly up to |
|---|---|
| MFM DD random jitter (Gaussian, rms) | 200 ns: all 16 seeds; 225 ns: 13 of 16; 250 ns: 3 of 16 |
| FM SD random jitter | 450 ns rms |
| MFM speed error | ±14% |

Real drives are expected to sit well inside these figures; captures of real discs on the bench (section 8, step 1) will show by how much. The PLL gains were chosen from a grid against these patterns: lower gains than Greaseweazle's (1/64 and 0.4, against 0.05 and 0.6) ride through random jitter better and still follow wobble.

## 7. What the Greaseweazle bench can and cannot test

**It can test:**
- the whole read path with real Greaseweazle flux, at every rate, from any image `gw write` accepts;
- real drive timing, by writing a `.scp` capture of a real disc;
- stepping, sides and index;
- the serial stream.

**Next, in the other direction**, it can test the write engine. The Pico plays a drive holding a disc: it generates each track with `fdc_wr`, in step with its own INDEX. `gw read` then decodes the tracks with Greaseweazle's own, independent decoders. That is the strongest available check of the writer.

**It cannot test:**
- the host bus (PIO0 against the Next or a BBC);
- real drive mechanics: step rate, head settle, motor spin-up, erase heads, how real media take a write splice, and whether inner tracks need write precompensation;
- the Next board's 74LS07 and 5 V side, and the 3" Amstrad drive.

Those need the board and real drives, as the last step.

## 7b. Commodore GCR: the WD1770's peer (engine 2.4, 23 Dec 2026)

The same engine, done the 1541's way, so that Read Sectors FDC (82) and Write Sectors FDC (83) take the 1541's presets too.

- **Cells:** one cell for each bit of the code, so the reader and writer are given half the GCR bit rate as their "data rate" (`rate_of()`: 154000 for 308 kbit/s). `fdc_wr` and its pulse width are unchanged: the PIO simulator checks the five rates (`sim_pio.py`).
- **Reader** (`fdc_read.c`): the same PLL, with runs of up to 2 zeros. A sync is 10 or more 1 cells; the first 0 after it is a block's first cell (both block IDs begin 01010). Then every 10 cells are one byte, flagged if a 5-bit code is invalid, until the next sync, gaps included.
- **Sector layer** (`fdc_sector.c`): header block (08, checksum, sector, track, ID2, ID1) and data block (07, 256 bytes, checksum), XOR checksums; an invalid code is a checksum error. The ID is C = track, H = 0, R = sector, N = 1, and the disk ID, which replies give in `data_crc` as logical mode does.
- **Write Sector** (`fdc_ctrl.c`): after the header's ID1, count 8 bytes (`GCR_GAP2_ITEMS`), then write a sync of five FF and the data block, 2640 cells, whole PIO words. That starts the new sync 12 cells before the old one on a track laid by logical mode (Keir's layout), and 4 before it on a 1541's own (8-byte gap), and ends before the old block's end. Held back if more than 2 bytes late (`GCR_LATE_ITEMS`).
- **Write Track:** gap4a, then sync, header block, gap2, sync, data block, gap3 for each sector, as logical mode's encoder lays them. No command uses it yet (Format Track FDC is deferred). ⚠ It runs on past the index by the index check (100 µs) and the PIO FIFO (8 words on the RP2350, 4 in the model), over gap4a, which is only 10 bytes (260 µs at 308 kbit/s): in the model sector 0 keeps 33 of its sync's 40 ones. Check this on the hardware before Format Track FDC offers GCR.
- **Tests** (`tests/ctrl_host`): every controller test on four GCR tracks (zones 1, 2 and 4, and zone 1 at 360 rpm), and a cross-check with logical mode's own codec (`gcr_ref.c`): the engine reads a track logical mode laid, splices sectors into it, and logical mode reads them; logical mode reads a track the engine laid.


## 7c. Apple II GCR: a second peer (engine 2.5, 23 Dec 2026)

The same engine, done Apple DOS's way, for the Apple II presets (123–127) in Read Sectors FDC (82) and Write Sectors FDC (83): 6-and-2 (`FDC_A2_62`, DOS 3.3 and ProDOS) and 5-and-3 (`FDC_A2_53`, DOS 3.1 and 3.2).

- **Cells:** one cell a bit, as for the 1541: `rate_of()` gives 127500 for 255 kbit/s. `sim_pio.py` checks the writer at that rate.
- **Reader** (`fdc_read.c`, `rd_cell_a2()`): the Disk II's latch. Cells shift in, and a byte is complete when its top bit is 1, so the 0s after a self-sync fall away. Every byte is an item; there are no mark items.
- **Sector layer** (`fdc_sector.c`, `a2_feed()`): the prologues are found in the last three bytes. An address field (D5 AA 96, or D5 AA B5) is four 4-and-4 values (volume, track, sector, checksum): C = track, H = 0, R = sector, N = 1, `disk_id` = the volume. A data field (D5 AA AD) within 100 bytes of a good address is decoded as it streams in: each byte's 6- or 5-bit value XORed into a running value, whose bits go straight to their places in the sector. The code tables are shared with the writer (`fdc_a2_62_code`, `fdc_a2_53_code`).
- **Write Sector** (`fdc_ctrl.c`): after the address field's last byte, count its epilogue (DE AA EB, `A2_GAP2_ITEMS`), then write 5 self-syncs (5-and-3: 10), D5 AA AD, the coded data, the checksum and DE AA EB, padded to a whole word with 1 cells. DOS 3.3 checks the address epilogue's DE AA, so it is never written over. The new prologue lands one self-sync before the old (logical mode's gap2 is 6, or 11) when the reply is immediate, and no later than it when the reply is a self-sync late. Held back if more than 2 bytes late (`A2_LATE_ITEMS`).
- **Write Track:** gap4a FF bytes, then for each sector gap3 self-syncs, FF, the address field, gap2 self-syncs and the data field, then FF to the index, as logical mode's encoder lays them. The volume is each sector's `disk_id[0]`. No command uses it yet (Format Track FDC is deferred).
- **Tests** (`tests/ctrl_host`): every controller test on a 6-and-2 and a 5-and-3 track, and the cross-check with logical mode's codec (`gcr_ref.c`, now for either GCR): the engine reads a track logical mode laid, splices sectors into it, and logical mode reads them; logical mode reads a track the engine laid. The track the engine lays has the same byte count as logical mode's (6,280 and 6,077).

## 8. Next steps

1. Build the bench; `gw write` DFS, ADFS and DOS images and `.scp` captures of real discs into it; compare with `capture.py`.
2. The reverse bench: Pico as a drive serving an image through `fdc_wr`, read back with `gw read`.
3. Run the loopback firmware on the board and record the measured decode cycles.
4. The WD1770 model on top: Read Sector, Read Address, Write Sector (splice), Write Track, Read Track, then type I commands with real step and settle timing.
5. Write precompensation in `fdc_wr`, if real drives show the need on inner tracks.

## Jobs for an emulated controller (27 December 2026)

`fdc_chip.c` gives the emulated 8271 and 1770 (`hardware/next-fdc/i8271`, `wd1770`) what the preset commands don't need: verify, read ID, one sector with its bytes passed on as they come, one sector written from bytes that are still arriving, and whole tracks with the 1770's codes. `fdc_ctrl.c` includes it only with `FDC_CHIP_JOBS`, so the ordinary images don't have it. `src/floppy_host.c` posts the jobs. Tests: `tests/ctrl_host`, and `tests/hostbus`, where Acorn's DFS and ADFS run on the engine and a disc of flux cells. Not yet run on a board.
