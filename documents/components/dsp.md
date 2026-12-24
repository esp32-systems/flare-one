# components/flaredsp : the DSP

Planned, phases 1 and 6.

- 2K words of program and 2K of data, both in internal RAM.
- **The program is decoded as it is loaded**, so an instruction is a handler and an address.
- The jump's delay, OFFSET and INTRUDE each change the next instruction. They are done by the run loop having the next one ready, as the real one's pipeline does.
- The multiply and the DMA are done at once. The debug build says if a program reads a result too soon.
- The DAC's values are put in a queue with their times. Core 1 makes sound from it.
- Speed matters most here : 5.91 million instructions a second, all the time.
