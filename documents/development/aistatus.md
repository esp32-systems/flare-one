# Status, for an AI picking this up

**Version 1.0 is released**, and its own files were tried on Linux, Windows (Wine) and the board, where it keeps to full speed (25th December 2026).

Started 24th December 2026, so that another model (or person) can carry on. It stands alone : read this first, then `plans.md`, then `hardware.md`, then the document for the part you are working on.

**TICK EACH BOX IN `plans.md` THE MOMENT THAT PART IS DONE, BEFORE STARTING THE NEXT.** If a box is too big to be ticked soon, split it.

## What it is

An emulator of the Flare One : a Z80, a blitter, a DSP and a direct colour video chip. It runs on the Olimex ESP32-P4-PC and, from the same code, on a PC with SDL3. That is what "twin" means here. It is C, with Python scripts. It is built around the structure of `/aux/claude/c128`, by the same owner, Paul Robson.

## Where it is now

**All eight phases in `plans.md` are done.** It starts CP/M, runs its programs, and runs the Hitchhikers demo right through, at full speed on the board, using under half of core 0. The board and the PC do exactly the same.

## What to do next

Its version 1.0 : `../todo.md` and `github.md`. What the owner hasn't seen or heard is in `../validation.md`, "User tested". The owner has tried the hardware on the board (25th December 2026). This would be worth doing :

- Try the other programs on the board's monitor. The owner has seen the 50Hz display, which seems fine, and heard the demo's explosion.

## What was checked, and what wasn't

- What was seen of each program is in `../validation.md`, and the tests are in `tests.md`.
- **The DSP is tested against the guide**, by a model made from it. The demo's 3D and samples work too, which use most of it. What they don't use, such as the comparators, is only as the guide says.
- The light pen and genlock are only tested by themselves : no program that uses them is known of.
- The timing agrees with the guide's pages 7 to 9. There is no real one to compare with.

## Working rules

- **No turbo** (the owner, 24th December 2026).
- **Keep going, and don't stop to ask** (the owner, 24th December 2026). Put issues in "Put off till later" in `plans.md`, with what was done meanwhile.
- **Start again** (the owner, 24th December 2026). Copy nothing from `/aux/claude/old/flare`. Its `resources/` can be read, for Slipstream, MAME and the data sheets.
- **The Z80 is the C128's** (the owner, 24th December 2026), not the Enterprise's : `/aux/claude/c128/source/components/z80`. Its instructions are made by `/aux/claude/spec-next/source/scripts/z80gen.py`.
- Other code is copied only from `/aux/claude`, and noted in `plans.md`, "What is reused". Don't change the other projects.
- Slipstream and MAME are read for facts and run to compare with, never copied.
- This project is MIT licensed (the owner, 24th December 2026). The guide and `software/` are on this PC, but aren't in git : `sources.md`.

These are `c128`'s rules, taken to be wanted here too :

- Commit at the end of each stage, and push it : `github.md`.
- Every document is a `.md` file, in short plain sentences. If something the user can see changes, change its document.
- Test what a change affects, not everything every time.
- Keep `../validation.md` up to date as each result is known. It is only for programs from outside.

## Traps

- **The 50Hz display's timing is 2112 x 757 at 80MHz, so that nothing in a line is rounded on the DSI link.** HDMI's own, at 74.25MHz, needs the audio PLL, which this board's chip (v1.3) can't use for the display : ESP-IDF aborts, and the board restarts for ever. `c128` has 2112 x 756, for its own rate.
- **Read "Where the guide is wrong" in `hardware.md` before changing the video, blitter or DSP.**
- **The blitter stops while the interrupt line is active, whether or not the Z80 has interrupts on.**
- A `.FL1` file expects a ROM's interrupt routine at `40038`, which Slipstream puts there. `FLAREStart()` does that.
- Slipstream says itself that its timing isn't right. Its INTRUDE instruction does nothing : the ports write the DSP's data at once.
- `c128`'s `vic2e` is GPL. Don't take from it.
- The DSP's names start `FDSP`, as `DSP` is the display.
- The board is `/dev/ttyACM0`, and is shared with the other projects : it has whichever was uploaded last.
- **The board's SD card has the owner's files.** This project's directory there is `/flare`. Touch nothing else.
- **`make emulator` fails, with "Text file busy", if `build/flare` is still running.**
- `control.py` uses a TCP port on the PC. Two emulators at once, and the second silently talks to the first.
