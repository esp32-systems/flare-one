# components/wd1770 : the disks

From the Enterprise's `enterprise_disk.c`.

- Two drives. A disk is a file of 720K : 80 tracks, each of side 0's 9 sectors, then side 1's. It is read into memory when it goes in.
- A command is done at once. Its data goes a byte at a time through port 33h, with no timing.
- The drive, side and ready lines are in port 22h, not the controller, so `FDCSelect()` and `FDCIsReady()` are for that.
- **What is written goes to the file half a second after the last write**, a track at a time, and before a disk is changed, a reset, or closing. Turning the board off sooner loses it.
- Formatting a track works, for 9 sectors of 512 bytes. Reading a whole track isn't done.
- `test/` does each command as the ROM does.
