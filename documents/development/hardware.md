# The hardware

What the Flare One has, as this emulator needs it. Bits are written 7 to 0. Page numbers are the original guide's, in square brackets in the margin of `../FLARE_ONE_text.pdf`.

**Guide** facts have a page or no mark. **Demo** is read in the Hitchhikers source, **ROM** in the ROM's bytes, and **Slipstream** in that emulator's source, as a fact and not copied. Anything only from Slipstream is a guess by its author, or may be.

## Timing

| | |
| --- | --- |
| Crystal | 17.734475MHz |
| Main clock | That divided by 1.5 : 11.823MHz. One hi-res pixel |
| Z80 | Half that, 5.91MHz. One T-state more for each memory cycle, not for I/O [7] |
| DSP | An instruction every two clocks, 5.91 million a second. Never slowed [9] |
| Blitter | A memory cycle every 4 clocks [7] |
| A line | 757 clocks, 64us. Counts 0 to 756, and 120 to 631 are the picture [21] |
| A frame | 312 lines, 50.06 a second. Counts 0 to 311, and 33 to 288 are the picture [22] |
| Lost in each line | Refresh and the video fetch : 25 clocks when the blitter runs [8], 1 or 2% for the Z80 [7] |

The bus goes to the DSP first, then a Z80 with an interrupt, then the blitter, then the Z80 [6].

## Memory [11]

| | |
| --- | --- |
| `00000`-`1FFFF` | ROM |
| `20000`-`2FFFF` | Screen 1 |
| `30000`-`3FFFF` | Screen 2 |
| `40000`-`FFFFF` | RAM |

The Z80 sees four banks of 16K, each any of 64 pages. All are page 0 after a reset. The blitter and DSP see all 1MB.

| File, in `software/flareone` | Size | Where | SHA-1 starts |
| --- | --- | --- | --- |
| `roms/FL1_ROM0_0000.rom` | 16K | `00000`. "Welcome to Flare One" | `6f608c67` |
| `roms/FL1_ROM1_CC00.rom` | 16K | `10000`, page 4 (Slipstream, and the demo's `CPMPAGE`). CP/M's command processor | `95927dec` |
| `disks/SYSTEM.DSK` | 720K | CP/M, `PAINT`, `PALDEMO`, `PALROT`, `DEMO`, `HELLO`, `STAT` | `9306cdab` |
| `disks/BLANK.DSK` | 720K | | `8c83f80e` |

## Ports [12, 13]

| | Written | Read |
| --- | --- | --- |
| 00-03 | Bank 0 to 3 | The same |
| 04, 05 | Horizontal, vertical count | Light pen 1, 2 |
| 06 | Baud rate. Bit 3 : 04 to 06 read the beam's position | Light pen 3 |
| 07 | Line of the interrupt | Clears the interrupt |
| 08, 09 | Command 1, 2 | |
| 0A | Border | |
| 0B, 0C | Scroll : low and high byte of the first address | |
| 0D | Transparent colour, for colour hold | |
| 0E, 0F | Palette : instead of magenta, and yellow | |
| 10, 11 | DSP data ; 11 then adds 1 to the address | The same |
| 12 | DSP data address | The same |
| 13 | DSP program | The same |
| 14 | Bit 0 : run. 0 is a single step | Status : 2-0 busy, 3 running |
| 15 | DSP program counter | The same |
| 18-1A | Blitter program address. Low, middle, high, in that order | 18 : keyboard data |
| 1B | Keyboard control | |
| 1C | | Keyboard status |
| 20, 21 | 20 : blitter command | Blitter destination, low and middle |
| 22 | General output | General input |
| 24-27 | UART 1 (RS232, variable rate) : control, data | 26, 27 : status, data |
| 28-2B | UART 2 (RS232, fixed) | As UART 1 |
| 2C-2F | UART 3 (MIDI) | As UART 1 |
| 30-33 | WD1770 : command, track, sector, data | Status, track, sector, data |
| 40 | A video digitiser (demo). Not done | |
| 50-53 | The palette board : address, data, mask, read address | Data |
| A0 | | The demo's controller : its buttons, 0 when pressed (demo) |
| C0 | The demo's moving chair (Slipstream). Not done | |
| E0 | 5 up and down, or 6 left and right | That one : 22 to 84, or 66 to 174 (demo) |

DSP ports of 16 bits are used twice, low byte first.

| | |
| --- | --- |
| Command 1 [23] | 7 genlock, 6 screen 2, 5 bit 8 of the vertical count, 4-3 bits 9-8 of the horizontal, 2 bit 8 of the interrupt's line |
| Command 2 [23] | 7 variable resolution, 6 ignore bits 7-6, 5 ignore bit 7 (or 3), 3 colour hold, 2 border incrusted, 1 incrustation, 0 hi-res (from the next line) |
| Light pen 3 [24] | 7-5 top bits of the vertical count, 4 video interrupt waiting, 3 the pen was seen, 2 vertical bit 8, 1-0 horizontal bits 9-8 |
| Keyboard control [14] | 2 interrupts on, 1 clock (0 holds it low), 0 reset, needed after each byte |
| Keyboard status [15] | 6 interrupts on, 5-3 the comparators, 0 a byte is ready |
| General output [16] | 6 screen 2, 5-4 spare, 3 disk side, 2-1 drive, 0 mute |
| General input [16] | 7-6 spare, 5 disk ready, 4 fire, 3 right, 2 left, 1 down, 0 up. The joystick's are 0 when pressed |

## Interrupts [10]

All use the Z80's one line, and each holds it until it is dealt with. The ROM uses mode 1 (ROM).

**In mode 0 the bus has to be a NOP.** The ROM turns interrupts on too soon, at "Press any key", in mode 0 and with its interrupt routine not yet in RAM. It only looks at the keyboard itself if interrupts are off. With a NOP, the first one turns them off and does nothing else, and it works. With FFh, which is RST 38, it never sees a key. Nobody knows what a real one's bus had.

 The video's comes 2 clocks into its line [22]. **While the line is active the blitter stops, even if the Z80 has interrupts off.**

## Video [18-25]

- A screen is 64K, in the order it is drawn, 256 bytes a line. Scrolling is an address. The line it starts on wraps in the 64K, but a line is read in one go, so sideways it wraps in its own 256 bytes.
- **Lo-res** : a byte is a pixel, `RRRGGGBB`. In 7 bits it is `-RRGGGBB`, and in 6 `--RRGGBB`. Two bits of red or green are levels 0, 2, 4 and 7.
- **Hi-res** : a byte is two pixels, **the low half first**, `IRGB`. Magenta (`x101`) and yellow (`x110`) are the palette registers' colours. With brightness, those are only `0101` and `0110`. The level of a colour is 2 for brightness alone, 5 for the colour alone, and 7 for both. In 3 bits it is 0 or 7.
- **Mixed** : bit 7 set makes that byte two hi-res pixels.
- **Colour hold** : the transparent colour becomes the last one that wasn't, starting from the border. It is done last.
- **The palette board** changes the 8 bit colour that comes out, to one of 6 bits each of red, green and blue. So hi-res colours are looked up after they have become 8 bits. The demo's file agrees : its text is colours Ch and Dh, which are E8h and EAh as 8 bits, and those two are the ones that were changed by hand in it. Slipstream looks up 0Ch and 0Dh, so has purple text, not blue.

## The blitter [35-65]

A command is 13 bytes. The first is written to port 20h, and the rest read from the program address. After each it reads the next command, and stops at one with RUN clear.

| Byte | |
| --- | --- |
| 0, command | 7 line, 6-5 loop type, 4 add the step to the destination, 3 and to the source, after each inner loop, 2 read the last three bytes again each time, 1 stop on collision, 0 run |
| 1-3, source | Low, middle, then 7 the half byte, 3-0 the top |
| 4-6, destination | The same |
| 7, mode | 7 source goes down, 6 destination goes down, 5 Y is the fraction (lines), 4 look-up, 3 hi-res, 2 bits to pixels, 1 inner count bit 8, 0 the step's half byte |
| 8, logic | 7 S and D, 6 S and not D, 5 not S and D, 4 neither. Don't write if : 3 the bytes are equal, 2, 1, 0 the destination's plane is greater, equal, less |
| 9 | Outer count |
| 10, 11, 12 | Inner count, step, pattern |

| Loop type | Each time |
| --- | --- |
| 0 | Read the destination, read the source, write |
| 1 | Read the source, write |
| 2 | Write |
| 3 | Read the source the first time only, then write |

- Addresses only change in their low 16 bits, so wrap in 64K [42]. The pattern is put in both data registers first.
- **Bits to pixels** : inner count 8 looks at bit 0, 7 at bit 1, and so on. 0 is no write [60].
- **Lines** : the destination is the point. The source's middle byte is the longer side, its low byte half that, the step the shorter side [53].

## The DSP [26-34]

An instruction is 5 bits of code and 11 of address. All numbers are two's complement.

| | | | |
| --- | --- | --- | --- |
| 00 | (n) = MZ0 | 10 | AZ = AX + (n), sets carry |
| 01 | (n) = MZ1, and clears MZ | 11 | AZ = AX - (n), sets carry |
| 02 | MX = (n), 12 bits | 12 | AZ = AX and (n) |
| 03 | MY = (n), starts the multiply, 7 instructions | 13 | AZ = AX or (n) |
| 04 | (n) = comparators | 14 | As 10, with carry |
| 05 | DMA0 = (n), starts the DMA | 15 | As 11, with carry |
| 06 | DMA1 = (n), top of its address | 16 | Carry clear : as 10. Set : AZ = (n), and clear it |
| 07 | DMD = (n) | 17 | AZ = (n) |
| 08 | (n) = DMD | 18 | DAC = (n) |
| 09 | NOP | 19-1B | DAC left, right, both |
| 0A | (n) = the INTRUDE address | 1C | NOP |
| 0B | OFFSET | 1D | PC = (n) |
| 0C | (n) = PC of the next instruction | 1E | NOP |
| 0D | AX = (n) | 1F | INTRUDE |
| 0E, 0F | (n) = AX, (n) = AZ | | |

- **A jump** : the instruction after it is done first.
- **OFFSET** : the address of the instruction after it is the data that the instruction before it used [31].
- **INTRUDE** : a word is moved to or from the Z80's port. Into the DSP only if the Z80 has just written one [31].
- A program is loaded with the DSP stopped. The guide says it is run as it loads [32]. That isn't done, and the demo doesn't mind.
- **The data port with the DSP stopped** goes straight to its memory (demo). Running, it waits for an INTRUDE. In the status, bit 0 is that half a word has been sent, 1 that a written one is waiting, 2 that the address was changed and that word hasn't been fetched. A write to port 11h changes it too : one INTRUDE stores the word, and the next fetches the new one [31]. The guide only says "busy".

## The keyboard

An IBM PC XT's, scan code set 1, so no E0 codes. Each byte's **bits are the other way round** (ROM), so bit 0 is 1 when a key is let go. After one, its reset bit is written, and then the next can come. To reset it, the ROM holds the clock low for 20ms, and waits for its AAh.

**The ROM replaces CP/M's line input** (function 10) with its own, which doesn't look at the letter CP/M keeps when it checks for Control-S. So one typed while a disk is being looked at is lost, and turns up later. That is the ROM's, not a mistake here.

## The disks

Two drives, chosen by port 22h : 02h the first, 04h the second, 08h side 1. Ready is bit 5, and **0 is ready**. The ROM waits for ever if it isn't. 80 tracks, 2 sides, 9 sectors of 512 bytes, numbered from 1 on both sides. In a file, a track's side 0 is followed by its side 1. Drives C and up are a hard disk at 50h (ROM), where the palette board is, and aren't done.

## .FL1 files

Bytes F1, C8 or CA, and words after them, low byte first.

| | |
| --- | --- |
| F1 | It is for the Flare One (Slipstream) |
| C8, segment, offset, unknown, size, data | Load it at segment x 16 + offset |
| CA, segment, offset | Start there |

The program expects banks 10h to 13h, mode 1, the stack at 03FCh, and an interrupt routine at `40038` : `F3 F5 DB 07 F1 FB ED 4D` (Slipstream).

## Where the guide is wrong, or says nothing

| | |
| --- | --- |
| Yellow, page 20 | `x110`, not `x011` as printed. Corrected by hand, and Slipstream agrees |
| Loop types, page 45 | 0 and 2 are printed the wrong way round. Corrected by hand, and page 59 agrees |
| Loop type 3 | Page 46 says it goes on as type 0, page 59 that it only writes. **Page 59 is followed**, and the ROM's and demo's characters are right |
| Planes, pages 39 and 62 | One is described from the source's side, the other from the destination's. Page 62 is followed |
| Lines, page 54 | A loop type 1 reads the point drawn on, not the source |
| **The DAC** | Codes 19 to 1B seem not to work. The demo uses 18, then the next instruction says where : 09 left, 1E right, 1C neither. (Demo for the codes, Slipstream for left and right.) **8000h is the middle**, as the demo sends that for silence |
| **The DMA's direction** | Not in the guide. The last use of DMD decides : read it, and the DMA reads ; write it, and it writes (demo, and Slipstream) |
| The multiplier | How it overflows, and what is read too soon, isn't said |
| The borrow | Whether SUB sets carry for a borrow, or for none, isn't clear. For a borrow is right : the demo's 3D and samples work |
| The WD1770's lines | Nothing says it can interrupt. Taken as polled |
| The blitter's idle cycles | "One or more" for an outer loop, or a write not done [8]. 2 clocks are used, a guess |
| Mute, port 22h bit 0 | Which way isn't said. The demo writes 0 and has sound, so 1 is mute |
| Bytes read at reserved ports | Not said. FFh is used |

## The board

Olimex ESP32-P4-PC : two RISC-V cores at 360MHz, 768K of internal RAM (about 570K free), 32MB of slower PSRAM, 1280 x 720 at 50 or 60Hz. `/aux/claude/c65-emulator/documents/hardware.md` has it in full. What `c128` found :

- What runs often is in internal RAM (`KEEPINRAM`). The instruction cache is small, so smaller code has been faster.
- Large arrays go on the heap, not in static memory, or it fails while starting.
- Running the program from PSRAM was more even than from flash.
