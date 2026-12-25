# Sources

No code was copied from another emulator.

| Source | Used for |
| --- | --- |
| The owner's C128 emulator | The build, the runtime, `common display usb hid keyboard sound storage network control`, and the Z80 |
| The owner's Spectrum Next emulator | `z80gen.py`, which makes the Z80's instructions |
| The owner's older Enterprise emulator | The WD1770 |
| The reference design's framework (the owner's) | `roms`, and the Windows version |
| The Flare One's guide, with its handwritten corrections | How the hardware behaves. `hardware.md` gives its pages |
| The Hitchhikers demo's source, https://github.com/Konix-Multisystem | How the machine was really used, where the guide doesn't say |
| Slipstream, and MAME | Read for facts, and run to compare with |

`plans.md`, "What is reused", has the versions.

## What isn't in the repository

The ROMs, the disks, the demo, the guide and the assembler are others', and were taken out of the whole history on 25th December 2026, before it was uploaded. The owner's copy has them, in `software` and `documents/reference`, and `buildfl1.py` and some tests need them. (The assembler is MIT licensed, https://github.com/Konix-Multisystem/FlareOne_Assembler, but came with the rest.)
