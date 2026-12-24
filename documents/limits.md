# Limits, and what was measured

What it doesn't do, what will differ, and how fast it is. 

## What it doesn't do

- Sound input, so the comparators always read 0.
- Frame grabbing. Genlock shows black or, on the PC, a picture, not video.
- The video digitiser at port 40h, the hard disk, and the demo's moving chair.
- Reading a whole track of a disk.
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

## How fast it is

Measured on the board on 24th December 2026, by `control.py cores` and `bench`, with sound and the display on. All are 50 frames a second, every one drawn.

| | Core 0 | Core 1, drawing |
| --- | --- | --- |
| The Hitchhikers demo, text and pictures | 44% | 6% |
| The same, 3D | 23% | 13% |
| CP/M | 18% | 4% |
| `PAINT` | 15% | 4% |
| A DSP program that never stops | 36% | 4% |

- Flat out, the demo runs at 5.9 times real speed.
- Sound takes 2% of core 1. It didn't break in 80 seconds of the demo.
- 166K of the board's internal memory is free.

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
- The blitter was only something like the real one. The figures above are with the real one.
- Copying each line for core 1, the ports and the disks aren't in these figures.
