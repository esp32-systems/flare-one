# GitHub, and putting it on the board

The repository is https://github.com/esp32-systems/flare-one, which is private.

**GitHub doesn't build it yet** : there is no `.github/workflows/build.yml`. The other systems' projects have one, which builds for Linux, Windows and the board at each push, and makes a release from a tag.

## A release

**First check that it basically works, on the PC and on the board** (the owner, 25th December 2026), with the commit that is to be released :

1. `make test`, at the top. Everything should be 0 wrong, and no picture changed.
2. On the PC, look at the picture this leaves. It should be CP/M's list of the disk, if the storage has `system.dsk` :

```
build/flare -headless -storage <directory> -speed 0 -frames 1500 -type ' \w\w\wDIR\n' -screenshot 1.ppm
```

3. The same on the board, with the file that GitHub built, and `control.py` : `type`, `shot`, and `cores` for the speed, which should be 50 frames a second.

If all that is right, `git tag v1.0`, and `git push origin v1.0`. **Then test the release's own files**, as they were built again, and write in the release what was checked.

## The board

| | |
| --- | --- |
| `make upload`, in `source/flare` | Build it here, and send it |
| `esptool write-flash 0 flare-board.bin` | A ready made file : `../install.md` has it for users |

The SD card isn't touched.

## The Windows version, here

`make windows`, in `source/flare`, makes `build/windows/flare.exe`. It needs `gcc-mingw-w64-x86-64`. Wine runs it.
