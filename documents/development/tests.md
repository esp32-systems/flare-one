# The tests

**`make test`**, at the top, runs all of these on the PC at once, in under 10 seconds.

| | Against | |
| --- | --- | --- |
| `source/components/z80/test` | Itself | The wait states : 7,164 instructions, against the bytes each really read and wrote |
| `source/components/flare/test` | A plain model | The Z80 reading and writing the running DSP's memory, by its ports |
| `source/components/flaredsp/test` | Worked out, and a plain model | 1,000 random programs, and short ones for what the guide describes |
| `source/components/flareblit/test` | Worked out from the guide, and itself | Each loop type, mode and comparison, and lines. 3,000 random commands by its quick routines and its general one |
| `source/components/flarevideo/test` | Worked out | Single pixels in each mode, scrolling, the interrupt, the beam, the palette, genlock |
| `source/components/wd1770/test` | Worked out | Each command, as the ROM does them, saving, and formatting |
| `source/tests/pictures/pictures.py` | How it was | 14 programs' pictures and sound. If one should have changed, look at it in `build/pictures`, then use `-keep` |

These are run by themselves.

| | Against | |
| --- | --- | --- |
| `make -C source/tests/z80 test` | A real Z80's results | ZEXDOC and ZEXALL, 67 tests each. Needs `zexdoc.com` and `zexall.com`, from `spec-next`'s tests |
| `source/scripts/twins.py` | The board against the PC | The same program for the same frames on both, then all the memory, chips and picture. Needs the board, and `build/flare -headless -control` |
| `source/tests/pictures/tone.py` | Worked out | The pitch and side of a tone the DSP makes |
| `source/tests/pictures/slipstream.py` | Slipstream | A picture of ours with one of its window |
| `source/tests/sanity` | Nothing : it measures the Z80, DSP and blitter on the board | `make upload` there, then `scripts/boardlog.py 25` |

Slipstream isn't a real machine, so where it differs the guide and the demo decide. Its Linux version is in `/aux/claude/old/flare/resources/software`. It needs `libglfw.so.3`, which isn't on this PC : the one in Python's `glfw` package worked.
