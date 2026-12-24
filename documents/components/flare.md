# components/flare : the machine

| File | |
| --- | --- |
| `flare_memory.c` | 1MB, the four banks, and the Z80 itself (built in here so memory is quick). A write to ROM goes to a page which is never read |
| `flare_machine.c` | Resetting, and running a line and a frame |
| `flare_ports.c` | Which chip each port belongs to, the DSP's ports, and the three UARTs with nothing plugged in. A port with nothing there is logged the first time |
| `flare_keyboard.c` | Keys to a PC XT keyboard's codes, the joystick, the demo's controller, and typing by itself |
| `flare_load.c` | `.FL1` files |
| `flare_sound.c` | Samples from what the DSP sent, and playing them |
| `flare_video.c` | The queue of lines for core 1, and drawing those that have changed |
| `flare_run.c` | The right speed, in step with the display, and pausing |

## A line of time

1. The keyboard's next byte, and the video's interrupt, if this is its line.
2. The Z80 runs for 757 clocks, less 11 for refresh. If it starts the blitter, that has the rest, and the next line is 25 less.
3. While the interrupt line is active the blitter waits, and the Z80 runs.
4. The DSP is run up to the same clock. A Z80 port 10h-15h does that first, too. Each of its DMAs takes 8 clocks off the next line.
5. The line's 256 bytes and registers are copied for core 1 to draw, if it is in the picture.

The clocks a part runs over by come off its next line.

## The two cores

Nothing core 1 does can change the machine, so the board and the PC always do the same. `source/scripts/twins.py` checks that. Changing the palette waits until the lines before it are drawn.

A frame isn't drawn if core 1 hasn't finished the last one. That only happens faster than real speed.

The sound is a queue of 50ms. Core 1 plays it up to 1% quicker or slower to keep it about that full, as the board's sound clock and the frames are never quite the same.
