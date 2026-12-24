# components/flarevideo : the video chip

Planned, phase 3.

- Core 0 keeps the registers and counters, and copies each line with the registers it has. Core 1 draws.
- A table of 256 colours turns a byte into the display's own. It is made again when a mask changes. Hi-res has one for a byte's two pixels, made again when a palette register changes.
- Colour hold is done afterwards, as on the real one, and has its own slower routine.
- The beam's position is worked out from the clock when a port is read. Nothing is counted.
- The four banks are on this chip, but are in `flare_memory.c`.
