# Validation

What has been tested, in order of complexity, simplest first.

- **Running** : ticked when Claude has seen it work, as "What was seen" says. Blank if it hasn't been tried, or hasn't got that far.
- **User tested** : ticked by the owner, after trying it by hand.

"The same" is that the board and the PC had the same memory, chips and picture after the same number of frames (`source/scripts/twins.py`).

## Flare One programs

All that are known of. They are in `software/flareone` and `software/sources`.

| Test | Subsystem | PC | Board | User tested | What it checks | What was seen |
| :--- | :--- | :---: | :---: | :---: | :--- | :--- |
| ZEXDOC and ZEXALL | Z80 | ✓ |  | n/a | Every instruction and flag | 67 of 67 passed, in both, with waits |
| The ROM's welcome screen | Z80, video, blitter | ✓ | ✓ |  | Starting from reset | Right on both |
| CP/M starts from `SYSTEM.DSK` | WD1770, keyboard | ✓ | ✓ |  | Reading, and the command line | Its prompt, and `DIR`, on both |
| `HELLO` | CP/M | ✓ | ✓ |  | A program runs | "Hello world." The same |
| `STAT` | CP/M | ✓ | ✓ |  | A program from Digital Research | 662K free. The same |
| `TYPE TYPEME.TXT` | CP/M | ✓ | ✓ |  | A longer file, and scrolling | It scrolls. The same |
| Saving to `BLANK.DSK` in the second drive | WD1770 | ✓ | ✓ |  | Writing, and two drives | Files saved to both drives on the PC, and there after a restart. On the board one was saved, and the file was the PC's exactly |
| `PALDEMO` | Video | ✓ | ✓ |  | Colours | All 256, changing. The same |
| `PALROT` | Video | ✓ | ✓ |  | Colours changing | They go round. The same |
| `PAINT` | Video, blitter | ✓ | ✓ |  | Drawing | Its menu, and the pointer moved by the joystick. **Drawing hasn't been tried.** The same |
| `DEMO` | Not known yet | ✓ | ✓ |  | Not known | Asks for a disk of samples, which there isn't. The same |
| Hitchhikers demo : pictures | Blitter | ✓ | ✓ |  | Copies, characters and lines | All of it, until it starts again. The still parts are Slipstream's to the pixel, but for the colour of the text (`development/hardware.md`). The same, after 24,500 frames |
| Hitchhikers demo : 3D | DSP, DMA, blitter | ✓ | ✓ |  | The DSP's arithmetic, in step with the Z80 | All eight shapes turn smoothly. The same |
| Hitchhikers demo : samples | DSP, DAC | ✓ | ✓ |  | INTRUDE, and sound | The explosion is played on both sides, by its samples. Heard on the board by the owner. It is the only sound in the demo : after it, the DSP has the 3D program, which makes none |
| Hitchhikers demo : the hand | Controller at E0h | ✓ |  |  | Choosing things | The mouse moves it, and choosing the German flag made it German |
