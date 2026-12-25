# Plan : Flare One emulator, SDL3 and ESP32-P4-PC

**Status : written 24th December 2026, and all eight phases were done that day.** The owner said to keep going without stopping to ask. Issues are put off, in "Put off till later", at the end.

An emulator of the Flare One (Flare Technology, 1988) : a Z80, a blitter, a DSP and a 256 colour video chip. It is a twin design, built around the structure of `/aux/claude/c128` : one set of component code, which runs in two places.

- **On the board** : the Olimex ESP32-P4-PC, with HDMI, a USB keyboard, mouse and gamepads, and the SD card.
- **On the PC** : the same code in an SDL3 window, the SD card being a directory. Only the hardware layer differs.

`hardware.md` is what is emulated. `aistatus.md` is where to start.

## What the owner asked for

- **An emulator of the Flare One's hardware, based on the C128 work.**
- **The Z80 is the C128's**, as it is better than the Enterprise's. (Looked at on 24th December 2026 : see "What is reused".)
- **Start again.** `/aux/claude/old/flare` isn't to be copied from.
- The guide is `documents/reference/FLARE_ONE_text.pdf`. ROMs, disks and sources are in `software/`. Neither is in the repository any more.

## Ground rules

- **Code is only copied from the owner's projects in `/aux/claude`**, as listed in "What is reused", and never from `old/flare`. Those projects aren't changed.
- **Slipstream and MAME are read for facts, and run to compare with. None of their code is copied.** Both are in `old/flare/resources`.
- **Nothing derived from xemu comes across** (C128's `vic2e`, which is GPL). It isn't needed.
- **The guide and `software/` are only on this PC** (25th December 2026). They were committed at first, and were taken out so that it can be uploaded : `sources.md`. The ROMs are files on the SD card : `../roms.md`.
- **This project is MIT licensed** (the owner). So nothing under the GPL can be copied in. What others wrote keeps its own notice : the lt8912b driver, and the Flare One assembler in `software/sources`, which is MIT too. The ROMs, CP/M, the demo and the guide came with no licence.
- **When sources disagree** : the demo's source, which ran on the machine ; then the guide with its handwritten corrections ; then Slipstream ; then MAME.
- **Style** : as `c128`. The boxed header, `/** @brief */`, comments after code in column 85, one component for each chip. Where behaviour is from the guide, give the page.

## Decisions

Easy to change, unless it says otherwise :

| | |
| --- | --- |
| Time | Counted in the machine's 11.82MHz clocks. A line is 757, a frame 312 lines, 50.06 a second. The Z80 has a T-state every 2 clocks, and the DSP an instruction every 2 |
| Accuracy | The Z80 and DSP a whole instruction at a time, the blitter a memory cycle at a time, the video a line at a time. Not cycle exact |
| Wait states | One T-state for every Z80 memory cycle (guide, page 7). Refresh and video fetches are taken off each line as a fixed amount |
| **The DSP is on core 0** | It is run up to the Z80's clock at the end of each line, and before a port 10h-15h is used. So results are always the same, and its DMA can't race the Z80. Phase 1 measured it : 27% of core 0 |
| The picture | Core 0 copies each line's 256 bytes, with the registers it was drawn with. Core 1 draws from that. So a program can change memory straight afterwards |
| Memory | 64 pages of 16K, each with a pointer. The two screens (128K) and the DSP's RAM are in internal RAM, and the rest in PSRAM |
| Display | 512 pixels doubled to 1024, with 128 of border each side. 256 lines in 720 rows : 208 are 3 rows high, and 48 are 2, evenly spread. Every line is seen. It is about 15% too wide, which the owner is happy with |
| Sound | From the DAC's values with their times, made into samples on core 0, and played by core 1 |
| Turbo | None (the owner) |

## What is being emulated

| Part | What it is |
| --- | --- |
| CPU | Z80 at 5.91MHz, with wait states |
| Memory | 1MB : 128K for ROM, two 64K screens, 768K of RAM. Four banks of 16K |
| Video | 256 x 256 in 256 colours, 512 x 256 in 16, or mixed. Scrolling, colour hold, line interrupt, beam position, light pen |
| Blitter | Command lists : fill, copy, lines, characters, planes, look-up, collision stop |
| DSP | 16 bit, 5.91 million instructions a second, 2K words each of program and data, DMA, 14 bit stereo DAC |
| Other | WD1770 with two drives, PC keyboard, joystick, three 6850 UARTs |

**Not included** : Bell-Fruit's machines (the owner), sound input, frame grabbing, and sending the UARTs anywhere real. Genlock shows black, or on the PC a picture, instead of video.

## What is reused

| Part | From | Changes |
| --- | --- | --- |
| Build system, SDL3 runtime, layout, `common`, `display`, `usb`, `hid`, `keyboard`, `sound`, `storage`, `network`, `control`, menu, settings | `c128`, at `1ebde42` | Names, and the machine's commands and menus |
| **Z80**, and its debugger | `c128`, at `1ebde42` | See below |
| `z80gen.py`, which makes the Z80's instructions | `spec-next`, as `c128` hasn't got it | The wait state for writes |
| WD1770 | `old/enterprise-plus` : `enterprise_disk.c` | Its ports, and the drive, side and ready lines, which are elsewhere here |

New : memory and ports, the video, the blitter, the DSP, the `.FL1` loader, and the machine.

**Why the C128's Z80** : it is a later version of the Enterprise's, by way of `spec-next`. It passes ZEXDOC there, and `spec-next`'s passes ZEXALL too. It has what the Enterprise's hasn't :

- It can stop after the instruction it is in (`z80.stop`). An `OUT` can start the blitter, which takes the bus.
- It says how far it has got when a port is used (`z80.elapsed`), so the beam's position and the DSP are right.
- It can add a T-state for each byte read (`z80.waits`).
- It reads code by a pointer to each page (`Z80_PAGES`). It was measured at 65MHz on the board.

**Two things were done to it** :

- **`z80.waits` is only for reads.** The Flare One's writes wait too, so they are counted. Not I/O. Nor had it counted any for an interrupt's own memory cycles, which it does now.
- It was made for the Next's Z80N. Its extra instructions, after `ED`, are gone, so they do nothing, as on a plain Z80.

## Layout

```
Makefile                      top level : build, clean, emulators
software/                     the ROMs, disks, demo and assembler source (not in the repository)
source/flare/                 the application : main.c, menu, settings, Makefile
source/components/
    common display usb hid keyboard sound storage network control      from c128
    z80/                      the CPU, and the debugger
    flarevideo/ flareblit/ flaredsp/ wd1770/                          the chips
    flare/                    memory, ports, interrupts, frame loop, keys, .FL1
source/runtime/               the PC's hardware layer
source/environment/           the build system, board and PC
source/scripts/               control.py, flash.py, boardlog.py, z80gen.py, getroms.py
source/tests/                 test applications ; tests/sanity is phase 1's
documents/                    these
```

A new component goes in both `source/components/CMakeLists.txt` and `source/runtime/CMakeLists.txt`.

## How it is shared between the cores

| Core 0 | Core 1 |
| --- | --- |
| The Z80 or the blitter, never both | Drawing the lines, and scaling |
| The DSP, and making samples | Playing them |
| Interrupts, the disk controller, and copying each line | USB, SD card, network |

One 360MHz core has 61 cycles for each Z80 T-state, 61 for each DSP instruction, and 122 for each blitter memory cycle. Phase 1 found that it is enough : the blitter and DSP together take 54% of core 0. The DSP is the one that never rests.

### If it is too slow

It wasn't, in phase 1. If it is later, in this order :

1. Decode the DSP's program as it is loaded, into handlers and operands. This is done.
2. Notice the DSP waiting in a loop, and skip it.
3. Put the DSP on core 1, behind the Z80's clock and never past it. A port 10h-15h waits for it. Its DMA would then see memory up to a line late.
4. Translate its program to RISC-V code. There are only 32 instructions.

## Phases

Each phase ends with it working on the PC and built for the board, and a commit to the local repository. **Each box is ticked the moment that part is done, before the next is started.**

### 1. The sanity check : is it fast enough?

`source/tests/sanity`, on the board, with the display on.

- [x] A local git repository, with a licence and `.gitignore`.
- [x] The framework copied from `c128` and renamed. `testdisplay` on the PC.
- [x] `testdisplay` on the board. (62 to 64 updates a second.)
- [x] The C128's Z80, with waits for writes, and without the Z80N's instructions. (ZEXDOC and ZEXALL : 67 of 67 each. Waits : 7,164 tests, none wrong.)
- [x] The Z80 flat out in a 1MB map in PSRAM : small loops, and code that misses the cache. (87 and 76MHz.)
- [x] The DSP's 32 instructions, decoded as loaded, running a loop of multiplies and DMA. (1,058 tests, none wrong. 27% of core 0.)
- [x] A plain blitter loop : read, read, write, on a screen in internal RAM. (27%.)
- [x] All as the real loop will : stopped at every line. The figures in `../limits.md`. (**Green** : 54% at most.)

| Result | Then |
| --- | --- |
| **Green** : DSP and Z80, or DSP and blitter, take under 60% of core 0 | Go on |
| **Amber** : under 90% | Go on, and do 2 of "If it is too slow" |
| **Red** : more | The DSP goes to core 1 |

### 2. The machine : memory, ports and interrupts

- [x] The ROMs taken by the build, and checked by their checksums.
- [x] The memory map, four banks, and ROM that can't be written.
- [x] Every port, those not written yet saying what was done to them.
- [x] The frame loop, the line interrupt and its acknowledge, and the interrupt line held.
- [x] The debugger, with banks, the beam and the interrupts. `control.py`.
- [x] **Done when** the ROM runs from reset until it needs hardware that isn't there, on both.

### 3. The video

- [x] Lo-res in 8, 7 and 6 bits, hi-res in 4 and 3, and the mode which mixes them.
- [x] The two palette colours, colour hold, border, scrolling, both screens.
- [x] The counters and the light pen's registers, read and written.
- [x] Lines copied by core 0 and drawn by core 1. Registers changed between lines.
- [x] **Done when** "Welcome to Flare One" is on the screen, on both. (If the ROM draws it with the blitter, this waits for phase 4.)

### 4. The blitter

- [x] The command, parameter, inner and outer loops, and all four loop types.
- [x] The logic unit, the comparator, planes, and bits to pixels.
- [x] Hi-res, with its half byte addresses. Wrapping in 64K.
- [x] Lines. Look-up. Parameters read again each time round.
- [x] Collision stop, reading the address, and going on afterwards.
- [x] The Z80 stopped while it runs, and let go while the interrupt line is active.
- [x] Tests with answers worked out by hand from the guide.
- [x] **Done when** the tests pass, and the ROM's own screens are right.

### 5. Keyboard, joystick and disks : CP/M

- [x] The keyboard as a PC's, sending its codes. (Set 1, an XT's, with the bits reversed.)
- [x] The joystick, from a gamepad or the keypad.
- [x] The WD1770, two drives, 720K disks, saved when written.
- [x] The UARTs answering as if nothing is plugged in. (In `flare_ports.c`.)
- [x] **Done when** `SYSTEM.DSK` starts CP/M, and `PAINT`, `PALDEMO`, `PALROT` and `DEMO` run, on both.

### 6. The DSP and sound

- [x] Loading, running, stopping and single steps from the Z80, and the status port.
- [x] Jumps with their delay, `OFFSET`, `INTRUDE` with its direction, the multiplier.
- [x] DMA, in both directions.
- [x] The DAC as the demo uses it, not as the guide says. See `hardware.md`.
- [x] Sound on both, stereo on the PC.
- [x] A test for each instruction. A tone of a known frequency.
- [x] **Done when** a DSP program plays a sample, on both.

### 7. The Hitchhikers demo

- [x] The assembler built, by `source/scripts`, into `build/`. (It was written for Windows. `scripts/windows` has what it wants from that, and one line is changed in a copy.)
- [x] The `.FL1` loader, from the command line, the menu and `control.py`.
- [x] The mouse as the light pen. Black, or on the PC a picture, for genlock. (The demo uses neither.)
- [x] The palette board at 50h-53h. The demo's controller at A0h and E0h. (The chair at C0h isn't needed.)
- [x] **Done when** the demo runs right through, with its 3D and its sound, on both.

### 8. The menu, settings and finishing

- [x] The menu : disks, programs, restart, volume, joystick, the 50Hz display. (50Hz is `c128`'s. The owner tried it on the board, and it seems fine.)
- [x] Settings kept in a file, `flare.cfg`.
- [x] Pictures compared with Slipstream's, by a script. (The demo's : all its pixels, but for the colour of the text. CP/M's weren't, as nothing here could type to it.)
- [x] The time the blitter and refresh really take (guide, pages 7 to 9). (As it says. Its idle cycles are a guess.)
- [x] A profile on the board, and what is slow made faster. (Nothing is : most of core 0 is waiting.)
- [x] `usage.md`, `limits.md` and `components/` say what is there, not what is planned.
- [x] **Done when** the demo is at 50 frames a second on the board, with unbroken sound.

## Put off till later

Things that would have been a question. Each says what was done meanwhile.

Nothing at the moment.
