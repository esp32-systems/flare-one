# components/flareblit : the blitter

Planned, phase 4.

- **It can be stopped after any memory cycle, and go on later.** An interrupt, the end of a line, or a collision can come in the middle. So all its state is kept in one structure.
- One general routine does everything, and is written first. The tests are made with it.
- Then quick ones for what is used most : a lo-res fill, a copy, and characters. Each has to give the same memory and the same clocks as the general one.
- Each memory cycle is 4 clocks. The ones where it does nothing are counted too (guide, page 8).
