# Using it

A Flare One with 1MB and two disk drives, on the Olimex ESP32-P4-PC board or on a PC.

**Nothing here works yet.** This is how it is planned to be, and will be put right as each part is written.

## Building it

In `source/flare` :

| | |
| --- | --- |
| `make emulator` | The PC version, `build/flare` |
| `make upload` | Build it for the board, and send it |

The ROMs come from `software/flareone/roms` (`ROMSOURCE` in the Makefile).

## The PC version

`build/flare -storage <directory> [options]`. The directory is its disk : everything given to `-a`, `-b` and the menu is inside it.

| Option | |
| --- | --- |
| `-a <file>` `-b <file>` | The disk in each drive : 720K, `.dsk` |
| `-load <file>` | A `.FL1` program on the PC : loaded and run |
| `-genlock <file>` | A picture to be behind the Flare One's |
| `-type <text>` | Type this once it is ready. `\n` is RETURN |
| `-speed <n>` | 1 to 16 times, or 0 for flat out |
| `-frames <n>` `-screenshot <file>` `-dump <file>` | Run this many frames, then save the picture or the memory, and close |
| `-debug` | Start stopped, in the debugger |

## The board

Put disks and programs on the SD card, in `/flare`. One called `system.dsk` there goes in the first drive by itself, if nothing else is in it.

## Keys that aren't the Flare One's

| | |
| --- | --- |
| Print Screen | The menu |
| Ctrl-Escape | Restart |
| Scroll Lock | The debugger |

All the others are the Flare One's own, as it uses a PC's keyboard.

## Joystick and light gun

The first gamepad is the joystick, or the numeric keypad if there isn't one. The mouse is the light pen or gun.
