# components/wd1770 : the disks

Planned, phase 5. From the Enterprise's `enterprise_disk.c`.

- Two drives. A disk is 720K : 80 tracks, two sides, 9 sectors of 512 bytes. The order of the sides in the file is to be checked against the ROM.
- A command is done at once. Its data goes a byte at a time through port 33h.
- The drive, side and ready lines are in port 22h, not the controller.
- A sector written is saved to the file.
