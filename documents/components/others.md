# The other components

All from `/aux/claude/c128`, at `1ebde42`.

| | |
| --- | --- |
| `common` | Small things, and the font |
| `display` | The HDMI display, or the PC's window |
| `usb`, `hid`, `keyboard` | USB, gamepads, mice and keys |
| `sound` | Playing samples |
| `storage` | The SD card, or a directory on the PC |
| `network` | Ethernet |
| `control` | `control.py`'s link. Its commands are listed in `control.c` |

- What all the emulators share (the display, USB, storage, network and so on) is a submodule, `source/shared`, from https://github.com/esp32-systems/components. Clone with `--recurse-submodules`, or the build fetches it. A part in `source/components` is used before one that is there.
