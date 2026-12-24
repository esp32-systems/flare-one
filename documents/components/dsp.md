# components/flaredsp : the DSP

The instructions are written, and tested. The Z80's ports and the sound are phase 6.

- 2K words of program and 2K of data, both in internal RAM.
- **The program is decoded as it is loaded**, so an instruction is the address of its code, and a pointer to its data.
- The run loop always has the next instruction ready, as the real one's pipeline does. A jump changes the one after that.
- An OFFSET and the instruction after it are always run together, so a run can be one longer than asked.
- SUB and SBC set carry for a borrow. The guide doesn't say, so this may be wrong.
- The multiply and the DMA are done at once.
- The DAC's values are put in a queue with their times. Core 1 makes sound from it.
- 5.91 million instructions a second take 27% of core 0.
- Its names start `FDSP`, as `DSP` is the display.
