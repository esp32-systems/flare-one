// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_machine.c
//      Purpose :   Running the Flare One, a line at a time.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Time is in the main clock, 757 to a line. The Z80 or the blitter has the bus, never both, and the
//      blitter has it if it wants it, unless something is interrupting [10]. The DSP runs beside them. It
//      is run up to the same time at the end of a line, and whenever the Z80 uses it.
//

#include "common_module.h"
#include "flare_machine.h"
#include "flareblit_module.h"
#include "flaredsp_module.h"
#include "wd1770_module.h"
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
#endif

#define LOST_Z80        (11)                                                        // Clocks of a line lost to the video and refresh [7]
#define LOST_BLITTER    (25)                                                        // and when the blitter is running [8]
#define LOST_DMA        (8)                                                         // For each of the DSP's [9]
#define ROM1            (0x10000)                                                   // Where the second ROM is

FLAREMACHINE flare;
static int left = 0;                                                                // Clocks of this line still to run
static uint32_t lastDMAs = 0;

bool FLAREInitialise(void) { return MEMInitialise(&flarePorts) && FDSPInitialise() && VIDInitialise(); }

void FLARESetROMs(const uint8_t *rom0,const uint8_t *rom1) {
    MEMLoad(0,rom0,FLARE_PAGE_SIZE);MEMLoad(ROM1,rom1,FLARE_PAGE_SIZE);
    FLAREReset();
}

/**
 * @brief      The reset line. Memory is kept, as it is in the real one.
 */
void FLAREReset(void) {
    const uint32_t frames = flare.frames;
    flare = (FLAREMACHINE){ .frames = frames };
    left = 0;
    MEMReset();Z80Reset();z80.waits = true;
    FVIDReset();BLTReset();FDSPReset();FDCReset();
    PRTReset();KEYReset();FSNDReset();
    lastDMAs = fdsp.dmas;
    FLAREUpdateInterrupt();
}

int KEEPINRAM(FLAREBeamX)(void) { return flare.start + z80.elapsed * 2; }

/**
 * @brief      The Z80's interrupt line is held by whatever wants it. When it goes, a waiting blitter goes on.
 */
void KEEPINRAM(FLAREUpdateInterrupt)(void) {
    flare.interrupt = fvid.pending || KEYInterrupts();
    Z80SetIRQ(flare.interrupt);
    if (blt.running && !flare.interrupt) z80.stop = true;
}

/**
 * @brief      A line. A part that runs on past the end has that taken off the next line.
 */
static void KEEPINRAM(_Line)(void) {
    left += FLARE_LINE - (flare.inBlitter ? LOST_BLITTER : LOST_Z80) - (int)(fdsp.dmas - lastDMAs) * LOST_DMA;
    lastDMAs = fdsp.dmas;flare.inBlitter = false;
    KEYLine();
    if (FVIDStartLine(flare.line) | KEYInterrupts()) FLAREUpdateInterrupt();
    while (left > 0) {
        if (blt.running && !flare.interrupt) {
            left -= BLTExecute(left);
            flare.inBlitter = true;
        } else {
            flare.start = FLARE_LINE - left;
            left -= Z80Execute((left + 1) / 2) * 2;
            left -= flare.skip;flare.skip = 0;
        }
    }
    flare.start = FLARE_LINE;z80.elapsed = 0;
    PRTRunDSP(FLARE_LINE);
    PRTEndLine();FSNDLine();
    VIDEndLine(flare.line);
}

/**
 * @brief      Run until the vertical count is 0 again. A program can change the count, so it may not be 312 lines.
 */
void FLARERunFrame(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    VIDStartFrame(draw);
    for (int n = 0;n < FLARE_LINES * 2;n++) {
        _Line();
        flare.line = (flare.line + 1) & 0x1FF;
        if (flare.line == FLARE_LINES) flare.line = 0;
        if (flare.line == 0) break;
    }
    KEYFrame();FDCUpdate();
    flare.frames++;
}
