# The tests

These are written. All but the first run on the PC, and take under a minute.

| | Against | |
| --- | --- | --- |
| `source/tests/sanity` | Nothing : it measures the Z80, DSP and blitter on the board | `make upload` there, then `scripts/boardlog.py 25` |
| `make -C source/tests/z80 test` | A real Z80's results | ZEXDOC and ZEXALL, 67 tests each. Needs `zexdoc.com` and `zexall.com`, from `spec-next`'s tests |
| `make -C source/components/z80/test test` | Itself | The wait states : 7,164 instructions, against the bytes each really read and wrote |
| `make -C source/components/flaredsp/test test` | Worked out, and a plain model | 1,000 random programs, and short ones for what the guide describes |

These are planned, with the phase that makes each.

| | Against | Phase |
| --- | --- | --- |
| `source/components/flare/test` | Itself : what is read and written at each address, for each bank | 2 |
| `source/components/flarevideo/test` | Worked out : every byte in every mode | 3 |
| `source/components/flareblit/test` | Worked out from the guide : each loop type, mode and comparison, and lines | 4 |
| `source/tests/pictures` | Slipstream's picture, for the same program | 8 |

Slipstream isn't a real machine, so where it differs the guide and the demo decide.
