# GitHub, and putting it on the board

The repository is https://github.com/esp32-systems/flare-one, which is private. `.github/workflows/build.yml` has GitHub build three things, each time `main` is pushed (unless only `development` or `components` documents changed) :

| | |
| --- | --- |
| `flare-linux` | The program, and SDL3. Built on Ubuntu 24.04, so for that or newer |
| `flare-windows` | The program, and SDL3. It is built on Linux, then started on Windows |
| `flare-board` | One file for the board, `flare-board.bin` |

They are at the bottom of the run's page, under "Actions", and are kept for 90 days. Each has the licence and the documents, and none has the ROMs.

## A release

**First check that it basically works, on the PC and on the board** (the owner, 25th December 2026), with the commit that is to be released :

1. `make test`, at the top. Everything should be 0 wrong, and no picture changed.
2. On the PC, look at the picture this leaves. It should be CP/M's list of the disk, if the storage has `system.dsk` :

```
build/flare -headless -storage <directory> -speed 0 -frames 1500 -type ' \w\w\wDIR\n' -screenshot 1.ppm
```

3. When GitHub has built it, `python3 source/scripts/flash.py` puts its file on the board, if it is free. Then the same, with `control.py` : `type`, `shot`, and `cores` for the speed, which should be 50 frames a second.

If all that is right, `git tag v1.0`, and `git push origin v1.0`. **Then test the release's own files**, as they were built again, and write in the release what was checked.

## The board

| | |
| --- | --- |
| `python3 source/scripts/flash.py` | Fetch GitHub's latest, and put it on the board. It needs `gh`, signed in |
| `make upload`, in `source/flare` | Build it here, and send it |
| `esptool write-flash 0 flare-board.bin` | A ready made file : `../install.md` has it for users |

The SD card isn't touched.

## The Windows version, here

`make windows`, in `source/flare`, makes `build/windows/flare.exe`. It needs `gcc-mingw-w64-x86-64`. Wine runs it.
