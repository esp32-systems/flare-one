# components/flarevideo : the video chip

- Core 0 keeps the registers, and copies each line with the registers it has. Core 1 draws from that, in `FVIDDrawLine()`.
- A table turns a byte into its 8 bit colour, and another a half byte. They are made again when a mask or a palette register changes.
- Plain lo-res has its own quick loop. Hi-res, mixed, colour hold and genlock share a slower one.
- `fvidPalette` is the last step, from 8 bits to red, green and blue. The palette board at 50h changes it.
- The beam's position is worked out from the clock when a port is read. Nothing is counted.
- The four banks are on this chip, but are in `flare_memory.c`.
- `test/` checks each mode, scrolling, the interrupt, the beam, the palette and genlock, by single pixels.
