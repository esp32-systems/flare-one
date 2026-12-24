# The tests

**None are written yet.** These are planned, with the phase that makes each. All but the first run on the PC.

| | Against | Phase |
| --- | --- | --- |
| `source/tests/sanity` | Nothing : it measures the Z80, DSP and blitter on the board | 1 |
| `source/tests/z80` | A real Z80's results : ZEXDOC, and T-states with the wait state worked out | 1 |
| `source/components/flare/test` | Itself : what is read and written at each address, for each bank | 2 |
| `source/components/flarevideo/test` | Worked out : every byte in every mode | 3 |
| `source/components/flareblit/test` | Worked out from the guide : each loop type, mode and comparison, and lines | 4 |
| `source/components/flaredsp/test` | Worked out : each instruction, the jump's delay, OFFSET, INTRUDE and DMA | 6 |
| `source/tests/pictures` | Slipstream's picture, for the same program | 8 |

Slipstream isn't a real machine, so where it differs the guide and the demo decide.
