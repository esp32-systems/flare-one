# ROMs

The Flare One needs two. Neither is in the repository, or built in.

## Where they go

**`/systems/roms/flare-one/` on the SD card**, each as a file of its own, with the name it has below. Make the two directories, and put them there. There is nothing to build or join.

- If either is missing, or is the wrong size, the display lists it. It starts by itself when they are both there.
- Or send them from the PC to a board that is running, even one that is waiting for them : `python3 source/scripts/control.py roms`. It sends what is in `build/roms/flare-one`, or in a directory given after it.
- **On the PC** the "SD card" is the `-storage` directory, so it is `systems/roms/flare-one/` in that. If they aren't there, `roms/flare-one/` beside the program is looked in.

## What is needed

| File | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `FL1_ROM0_0000.rom` | 16384 | The first page : it starts here | `95ae9d9814ca5c551c81641e7e2a51c8661811ac3104c4c0b9e497ef6b588407` |
| `FL1_ROM1_CC00.rom` | 16384 | The second | `77782f8adff9a84e17b39c474905103d60dc8e2413264487ef094b00cc2fc805` |

The disks and programs aren't here either. CP/M needs its disk, `SYSTEM.DSK`.

## Getting them

The machine was only ever a prototype. Where this project's copies first came from wasn't written down, so there is no address to give.

## May they be published?

Not that is known of. They are Flare Technology's, and CP/M is Digital Research's.
