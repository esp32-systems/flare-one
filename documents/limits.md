# Limits, and what was measured

What it doesn't do, what will differ, and how fast it is. **As planned on 24th December 2026 : only the Z80, the memory and the DSP are written.**

## What isn't planned

- Sound input, so the comparators always read 0.
- Frame grabbing. Genlock shows a plain colour or a picture, not video.
- The UARTs and MIDI going anywhere. They answer as if nothing is plugged in.
- An interlaced picture, made by changing the counters.
- Bell-Fruit's quiz machines, which used the same chips (the owner).

## Where it will differ from a real one, on purpose

- **Not cycle exact.** The Z80 and DSP are run a whole instruction at a time, and refresh is a fixed part of each line.
- **The picture is a line at a time.** A register changed in the middle of a line is seen from the next.
- **Disk commands finish at once**, with no waiting for the head or the disk to turn.
- **Lines aren't all the same height** : 256 have to fit in 720 rows, so 48 are 2 rows high, and the rest 3.
- **The picture is about 15% wider** than a real one's.
- **Sound is mono on the board**, as its sound chip has one channel. It is stereo on the PC.
- **50 frames a second on a 60Hz display** judders. The board can show 50Hz, if the monitor can.

## What nobody knows

There is no Flare One here to compare with. Parts of the DSP aren't in the guide, and are worked out from one demo. They are listed in `development/hardware.md`.

## Measured before, in the other projects

What this can be expected to be like. **None of it is from this emulator.**

| On the board | |
| --- | --- |
| `c128`'s Z80, which is used here, flat out | 65.0MHz |
| The same, stopped at each line | 53.6MHz. 7% of core 0 at 4MHz |
| `c128`, drawing 80 columns and all else on core 1 | 15% of it, in CP/M |

## Phase 1 : is it fast enough?

**Yes.** Measured on the board on 24th December 2026, by `source/tests/sanity`. The display was on, but nothing was drawn and there was no sound or USB in use. All but the first two are stopped at every line, for 15,618 lines, which is a second. "Worst" is the slowest 16 lines, about a millisecond.

| | Core 0 | Worst |
| --- | --- | --- |
| Z80 flat out, ordinary code | 87MHz | |
| Z80 flat out, 720K of code with no loops | 76MHz | |
| Z80, ordinary code | 7.8% | 18% |
| Z80, 720K of code | 8.6% | 16% |
| Blitter, a plain loop | 27.1% | 29% |
| DSP, eight voices | 26.8% | 29% |
| DSP, with DMA | 26.2% | 27% |
| Z80 and DSP | 33.6% | 44% |
| Z80, 720K of code, and DSP with DMA | 34.9% | 42% |
| **Blitter and DSP with DMA** | **53.9%** | 56% |

- The board's results are the same as the PC's : sums of all the RAM, after the same number of lines.
- **The blitter was only something like the real one.** Lines, hi-res and look-up may be slower. Phase 4 measures it again.
- Copying each line for core 1, the ports and the disks aren't in these figures.
