# Validation

What has been tested, in order of complexity, simplest first.

- **Running** : ticked when Claude has seen it work, as "What was seen" says. Blank if it hasn't been tried, or hasn't got that far.
- **User tested** : ticked by the owner, after trying it by hand.

**Nothing has been tried yet.**

## Flare One programs

All that are known of. They are in `software/flareone` and `software/sources`.

| Test | Subsystem | PC | Board | User tested | What it checks | What was seen |
| :--- | :--- | :---: | :---: | :---: | :--- | :--- |
| ZEXDOC | Z80 |  |  | n/a | Every documented instruction and flag |  |
| The ROM's welcome screen | Z80, video, blitter |  |  |  | Starting from reset |  |
| CP/M starts from `SYSTEM.DSK` | WD1770, keyboard |  |  |  | Reading, and the command line |  |
| `HELLO` | CP/M |  |  |  | A program runs |  |
| `STAT` | CP/M |  |  |  | A program from Digital Research |  |
| `TYPE TYPEME.TXT` | CP/M |  |  |  | A longer file, and scrolling |  |
| Saving to `BLANK.DSK` in the second drive | WD1770 |  |  |  | Writing, and two drives |  |
| `PALDEMO` | Video |  |  |  | Colours |  |
| `PALROT` | Video |  |  |  | Colours changing |  |
| `PAINT` | Video, blitter |  |  |  | Drawing |  |
| `DEMO` | Not known yet |  |  |  |  |  |
| Hitchhikers demo : pictures | Blitter |  |  |  | Copies, characters and lines |  |
| Hitchhikers demo : 3D | DSP, DMA, blitter |  |  |  | The DSP's arithmetic, in step with the Z80 |  |
| Hitchhikers demo : samples | DSP, DAC |  |  |  | INTRUDE, and sound |  |
| Hitchhikers demo : light gun, genlock | Video |  |  |  | The light pen's registers, incrustation |  |

## Bell-Fruit's machines

Only if phase 9 is done.

| Test | PC | Board | User tested | What was seen |
| :--- | :---: | :---: | :---: | :--- |
| Every Second Counts |  |  |  |  |
| Treble Top |  |  |  |  |
| Quizvaders |  |  |  |  |
| A Question of Sport |  |  |  |  |
| Brain Box II |  |  |  |  |
