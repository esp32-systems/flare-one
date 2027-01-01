# Using it

A Flare One with 1MB and two disk drives, on the Olimex ESP32-P4-PC board or on a PC.

## Building it

In `source/flare` :

| | |
| --- | --- |
| `make emulator` | The PC version, `build/flare` |
| `make upload` | Build it for the board, and send it |
| `make windows` | The Windows version, `build/windows/flare.exe` |

Its ROMs are files, which it needs to start : `roms.md`.

`python3 source/scripts/buildfl1.py` makes the Hitchhikers demo, as `build/hitch.fl1`. It needs cmake, flex and bison.

## Starting

Press a key at the welcome screen, and CP/M starts from the first drive. `DIR` lists the disk. `PAINT`, `PALDEMO` and `PALROT` are on `SYSTEM.DSK`. (`DEMO` wants a disk of samples, which nobody has.)

A letter typed while a disk is being looked at is lost. The real one's ROM does that.

## The PC version

`build/flare -storage <directory> [options]`. The directory is its SD card : everything given to `-a`, `-b` and the menu is inside it.

| Option | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| `-a <file>` `-b <file>` | The disk in each drive : 720K, `.dsk` |
| `-load <file>` | A `.FL1` program on the PC : loaded and run |
| `-genlock <file>` | A picture on the PC to be behind the Flare One's : a PPM file, 256 x 256 |
| `-keypad` | The numeric keypad is the joystick |
| `-type <text>` | Type this once it is ready. `\n` is RETURN, and `\w` waits a second |
| `-speed <n>` | 1 to 16 times, or 0 for flat out |
| `-frames <n>` | Run this many frames, then close |
| `-screenshot <file>` `-dump <file>` | Save the picture (PPM), or the 1MB, when it closes |
| `-sound <file>` | Save the sound (WAV), with `-frames` |
| `-debug` | Start stopped, in the debugger |
| `-headless` | No window or sound |
| `-control` | Let `control.py` control it |

## The board

Put disks and programs on the SD card, in `/software/flare-one`. One called `system.dsk` in `/systems/roms/flare-one` goes in the first drive by itself, if nothing else is in it. **After saving, wait a second before turning it off.**

## Keys that aren't the Flare One's

| | |
| --- | --- |
| Ctrl-F11 | The menu |
| Ctrl-Escape | Restart |
| Scroll Lock | The debugger |
| Ctrl-F12 | Turbo : as fast as it will go, and back to normal |

All the others are the Flare One's own, as it uses a PC's keyboard.

## The debugger

| | |
| --- | --- |
| Scroll Lock | Stop, and run again |
| F5, Escape | Run |
| F7, F8 | One instruction, or over a call |
| F9 | A breakpoint at the top line, or none |
| F2 | Back to where it is |
| F1 | Restart |
| F3, then F4 and F6 | The memory is a page of the RAM, and the one before or after |
| 0-9, A-F | The code's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab, held | The picture |

## The menu

The arrows move and change, RETURN chooses, and ESC goes back.

| | |
| --- | --- |
| Restart | The reset button. The memory is kept |
| Drive A, Drive B | A disk, 720K |
| Run a program | A `.FL1` file, such as the demo |
| Keypad | The keys, or the joystick : 8 4 6 2, and 0 or 5 to fire |
| Speed, Volume | |
| Display | The board's, 60Hz or 50Hz. 50Hz is smoother, if the monitor can. It goes back by itself if you don't say that you can see it |

What is changed is kept in `flare.cfg`, in `/software/flare-one` on the board.

## Joystick, mouse and light pen

The first gamepad is the joystick, or the keypad if the menu says so. The mouse is the light pen, while its left button is held.

In the Hitchhikers demo the mouse moves the hand, once it has said hello in all its languages, which takes most of a minute. Click on a flag or an arrow.

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts programs, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py shot   save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
