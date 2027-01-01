# Changes

What has changed, newest first.

## 1st January 2027 : version 1.5

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.4

- **On the SD card, everything but the ROMs is in `/software/flare-one`**, which was `/flare-one`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/flare-one`.
- **The function keys are the computer's own again** : of those that controlled the emulator only Ctrl-F12 (turbo) is left, and the rest is in the menu (Print Screen).
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.3

- **On the SD card, the ROMs go in `/systems/roms/flare-one`**, which were in `/roms`. **Everything else is in `/flare-one`**, which was `/flare`. Move yours, or it won't find them.
- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
- **The menu's lists start in `/flare-one`**, if it is there and nothing has been chosen yet, and not at the top of the card.
- **The lists of files show everything.** What can't be used here is grey, after the rest.

## 28th December 2026 : version 1.2

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.
- **`control.py` is the same in every one of these emulators.** What is only for this one is in `machine.py`, beside it. All the commands are in `documents/control.md`. Some have changed : `run` takes its frames in decimal. It can `try` a file from the PC, and `shot` takes PNG or PPM.
- **The debugger's keys are the same in every one of these emulators.** Up and Down move its memory, and Escape runs it. They are all in `documents/usage.md`.
- **The debugger's cycles are those since the frame began**, in decimal.
- **The debugger's names are green and its values cyan**, in columns.

## 26th December 2026 : version 1.1

- **The board's green LED flashes while something loads.**
- **In a list of files, a letter goes to the first name that starts with it**, and again to the next.

## 25th December 2026 : version 1.0

- **Version 1.0 is released.**

## 25th December 2026

- **The ROMs are files on the SD card**, in `/roms/flare1`, and aren't built in. If one is missing the display says so, and it starts when they are there. `control.py roms` sends them.
- **There is a Windows version.**
- With its ROMs on the card, the board starts CP/M and lists the disk as the PC does, at 50 frames a second, with 18% of core 0.
- The framework is the reference design's, as the other systems have.
- The ROMs, disks, demo and guide were taken out of the repository and its history. There are documents for installing it, the ROMs, what is left and GitHub.

## 24th December 2026

- **The board's 50Hz display is steadier.** Its lines are now a whole number of the DSI link's clocks, and it is 50.04Hz. The owner saw it glitch now and then before, and says that it is better.
- After writing to the DSP by port 11h, the status is busy until the next word has been fetched. A program that read it straight afterwards had its own word back. There is a test for it.
- **All the phases are done.** The ROM, CP/M and its programs, and the Hitchhikers demo run on the board and the PC, and do the same on both.
- The machine : ports, interrupts, keyboard, joystick, disks, sound, `.FL1` files, the menu, settings, and `control.py`.
- The video chip, the blitter and the disk controller, with tests for each. `make test` runs them all.
- `buildfl1.py` builds the assembler and the demo. `twins.py` compares the board and the PC.
- The guide, ROMs, disks and sources are in the repository, and the project is MIT licensed.
- **Phase 1 : it is fast enough.** The blitter and DSP together take 54% of a core. The DSP is on core 0.
- The DSP, the 1MB of memory, and the Z80 with its waits, with tests for each.
- The framework is copied from `c128`.
- The project was started : the plan, the hardware, and the other documents.
- The Z80 is to be the C128's, not the Enterprise's.
