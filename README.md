# flare-one

### Flare One emulation on the ESP32-P4-PC board

This is an emulator of the Flare One, Flare Technology's prototype of 1988, for the Olimex ESP32-P4-PC (HDMI, USB keyboard and gamepads, SD card) and, with the same code, for a PC. Its ROMs aren't here : `documents/roms.md` says which they are, and where they go.

| | |
| :-: | --- |
| **The machine** | A Z80, 1MB, the blitter, the DSP, and 256 colours. |
| **Programs** | CP/M from a disk (720K, `.dsk`), or a `.FL1` file from the menu. |
| **The menu (Print Screen)** | Drives, programs, the joystick, speed and volume. |
| **The debugger (Scroll Lock)** | Registers, code, the banks, the beam and memory. |

```
make -C source/flare run         on the PC
make -C source/flare upload      on the board
```

## Documents

| In `documents/` | |
| --- | --- |
| `install.md` | Putting a ready made version on the board, or on Windows |
| `roms.md` | The ROMs it needs, and where they go |
| `usage.md` | Building and using it : options, keys, menu, `control.py` |
| `limits.md` | What it doesn't do, and its speed |
| `enhancements.md` | What it has that a real one doesn't |
| `validation.md` | Programs that were tried |
| `todo.md` | What is left to do |
| `components/` | A page for each of the parts |
| `development/` | For working on it. Start with `aistatus.md` |

It is under the MIT licence (`LICENSE`), with some parts by others (`NOTICE`).
