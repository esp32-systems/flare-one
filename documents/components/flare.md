# components/flare : the machine

Only `flare_memory.c` is written. The rest is planned, for phases 2, 5 and 7.

| File | |
| --- | --- |
| `flare_memory.c` | 1MB, the four banks, and the Z80 itself (built in here so memory is quick). A write to ROM goes to a page which is never read |
| `flare_ports.c` | Which chip each port belongs to |
| `flare_run.c` | A line and a frame of time, and the right speed |
| `flare_keyboard.c` | Keys to a PC keyboard's codes, the joystick, and typing by itself |
| `flare_load.c` | `.FL1` files |
| `flare_uart.c` | The three 6850s, with nothing plugged in |

## A line of time

1. The video's interrupt, if this is its line.
2. The Z80 runs up to 757 clocks, less refresh. If it starts the blitter, that has the rest.
3. While the interrupt line is active the blitter waits, and the Z80 runs.
4. The DSP is run up to the same clock. A Z80 port 10h-15h does that first, too.
5. The line's 256 bytes and registers are copied for core 1 to draw.

The clocks a part runs over by come off its next line.
