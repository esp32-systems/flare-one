# Status, for an AI picking this up

Started 24th December 2026, so that another model (or person) can carry on. It stands alone : read this first, then `plans.md`, then `hardware.md`, then the document for the part you are working on.

**TICK EACH BOX IN `plans.md` THE MOMENT THAT PART IS DONE, BEFORE STARTING THE NEXT.** If a box is too big to be ticked soon, split it.

## What it is

An emulator of the Flare One : a Z80, a blitter, a DSP and a direct colour video chip. It runs on the Olimex ESP32-P4-PC and, from the same code, on a PC with SDL3. That is what "twin" means here. It is C, with Python scripts. It is built around the structure of `/aux/claude/c128`, by the same owner, Paul Robson.

## Where it is now

**Phase 1 is done, but for what `plans.md` says.** There are the framework, the Z80 in its 1MB of memory, and the DSP, with tests. It is fast enough, with the DSP on core 0. There is no machine yet, so no ROM has been run.

## What to do next

Phase 2 in `plans.md` : the ports, the frame loop and interrupts, so the ROM starts. `control` was left behind in `c128`, as it is mostly about its chips, and is wanted now.

## What was checked, and what wasn't

- The guide was read through, and `hardware.md` made from it, with the demo's source, the ROMs' bytes and Slipstream's source for what it leaves out.
- `software/` and the guide are the same as those in `old/flare`.
- **None of the Flare One's programs have been run** : not the ROMs, the demo, the assembler or Slipstream.
- **The DSP is tested only against the guide**, by a model made from it. So a mistake in the guide, or in reading it, is in both.

## Working rules

- **No turbo** (the owner, 24th December 2026).
- **Keep going, and don't stop to ask** (the owner, 24th December 2026). Put issues in "Put off till later" in `plans.md`, with what was done meanwhile.
- **Start again** (the owner, 24th December 2026). Copy nothing from `/aux/claude/old/flare`. Its `resources/` can be read, for Slipstream, MAME and the data sheets.
- **The Z80 is the C128's** (the owner, 24th December 2026), not the Enterprise's : `/aux/claude/c128/source/components/z80`. Its instructions are made by `/aux/claude/spec-next/source/scripts/z80gen.py`.
- Other code is copied only from `/aux/claude`, and noted in `plans.md`, "What is reused". Don't change the other projects.
- Slipstream and MAME are read for facts and run to compare with, never copied.
- Never commit, or put anywhere else, the ROMs, disks or games, unless the owner says so.

These are `c128`'s rules, taken to be wanted here too :

- Commit to the local repository at the end of each phase. Never push unless asked.
- Every document is a `.md` file, in short plain sentences. If something the user can see changes, change its document.
- Test what a change affects, not everything every time.
- Keep `../validation.md` up to date as each result is known. It is only for programs from outside.

## Traps

- **Read "Where the guide is wrong" in `hardware.md` before writing the video, blitter or DSP.**
- **The blitter stops while the interrupt line is active, whether or not the Z80 has interrupts on.**
- A `.FL1` file expects a ROM's interrupt routine at `40038`, which Slipstream puts there. The file is F1, then blocks which start C8 (load) or CA (run).
- Slipstream says itself that its timing isn't right. Its INTRUDE instruction does nothing : the ports write the DSP's data at once.
- `c128`'s `vic2e` is GPL. Don't take from it.
- The DSP's names start `FDSP`, as `DSP` is the display.
- The board is `/dev/ttyACM0`, and is shared with the other projects : it has whichever was uploaded last.
- **The board's SD card has the owner's files.** This project's directory there is `/flare`. Touch nothing else.
- `control.py` uses a TCP port on the PC. Two emulators at once, and the second silently talks to the first.
