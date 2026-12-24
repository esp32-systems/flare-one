# components/flareblit : the blitter

- **It can be stopped after any pixel, and go on later.** An interrupt, the end of a line, or a collision can come in the middle. So all its state is kept in `blt`.
- Addresses are kept in half bytes, as hi-res needs.
- One general routine, `_Pixel()`, does everything. `_Quick()` does a lo-res fill or a plain copy, several pixels at a time.
- Each memory cycle is 4 clocks. One where it does nothing is 2, which is a guess.
- After a collision the address is where it was. Writing RUN goes on from the next pixel, and writing anything else, or a new program address, gives it up.
- `test/` has commands with answers worked out from the guide, and 3,000 random ones that must be the same by the quick and general routines, in one go or in pieces.
