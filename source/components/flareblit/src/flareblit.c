// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flareblit.c
//      Purpose :   The Flare One's blitter.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A command is 13 bytes : the first is written to a port, and the rest are read from memory, and
//      then the next command, until one hasn't its RUN bit set. It can stop between any two pixels, as
//      an interrupt or the end of a line can come in the middle, so everything is kept in blt.
//
//      Addresses are in half bytes, which are hi-res pixels. A lo-res pixel is two. Only the low 64K of an
//      address changes. The lower half of an address is the low half of the byte, and the left pixel.
//
//      Page numbers are of the guide. Where it says nothing, see documents/development/hardware.md.
//

#include <string.h>
#include "common_module.h"
#include "flare_memory.h"
#include "flareblit_module.h"

enum { C_RUN = 0x01,C_COLST = 0x02,C_PARRD = 0x04,C_SRCUP = 0x08,C_DSTUP = 0x10,C_LINDR = 0x80 };
enum { M_STEP8 = 0x01,M_ILCNT8 = 0x02,M_CMPBIT = 0x04,M_HIRES = 0x08,M_LKUP = 0x10,M_YFRAC = 0x20,M_DSIGN = 0x40,M_SSIGN = 0x80 };
enum { L_CMPLT = 0x01,L_CMPEQ = 0x02,L_CMPGT = 0x04,L_CMPBEQ = 0x08 };

#define CYCLE           (4)                                                         // Clocks for a byte read or written [7]
#define IDLE            (2)                                                         // For a write that isn't done, or an outer loop. The
                                                                                    // guide only says "one or more" [8]
#define LINE_DOWN       (512)                                                       // Half bytes in a line of the screen

FLAREBLITTER blt;

void BLTReset(void) { memset(&blt,0,sizeof(blt)); }

void BLTSetProgram(int byte,uint8_t data) {
    const int shift = byte * 8;
    blt.program = ((blt.program & ~(0xFFu << shift)) | ((uint32_t)data << shift)) & 0xFFFFF;
    blt.collided = false;                                                           // It won't be going on with the last one.
}

static inline uint8_t _Next(void) {
    const uint8_t d = MEMRead(blt.program);
    blt.program = (blt.program & 0xF0000) | ((blt.program + 1) & 0xFFFF);
    return d;
}

static inline uint32_t _Address(void) {
    uint32_t a = _Next();
    a |= _Next() << 8;
    const uint8_t top = _Next();
    return ((a | ((uint32_t)(top & 15) << 16)) << 1) | (top >> 7);
}

/**
 * @brief      Add to an address, or subtract. The top 4 bits don't change [42].
 */
static inline uint32_t _Add(uint32_t a,uint32_t n,bool down) {
    return (a & 0x1E0000) | ((down ? a - n : a + n) & 0x1FFFF);
}

/**
 * @brief      Ready to go round the inner loop.
 */
static void _StartInner(void) {
    blt.count = blt.inner | ((blt.mode & M_ILCNT8) ? 0x100 : 0);
    if (blt.count == 0) blt.count = 0x200;                                          // 1 to 512 [46]
    blt.sourceData = blt.destinationData = blt.pattern;
    blt.sourceRead = false;
}

static int _Parameters(void) {
    blt.inner = _Next();
    blt.step = _Next() * 2 + (blt.mode & M_STEP8);
    blt.pattern = _Next();
    _StartInner();
    return 3 * CYCLE;
}

static int _Load(void) {
    blt.source = _Address();blt.destination = _Address();
    blt.mode = _Next();blt.logic = _Next();blt.outer = _Next();
    blt.inside = true;blt.commands++;
    return 9 * CYCLE + _Parameters();
}

/**
 * @brief      The end of an inner loop [49].
 */
static int _Outer(void) {
    if (--blt.outer == 0) {
        blt.command = _Next();blt.inside = false;
        blt.running = (blt.command & C_RUN) != 0;
        return CYCLE;
    }
    if (blt.command & C_DSTUP) blt.destination = _Add(blt.destination,blt.step,blt.mode & M_DSIGN);
    if (blt.command & C_SRCUP) blt.source = _Add(blt.source,blt.step,blt.mode & M_SSIGN);
    if (blt.command & C_PARRD) return IDLE + _Parameters();
    _StartInner();
    return IDLE;
}

/**
 * @brief      The next point of a line [53]. The source address is the longer side (its middle byte), and what is
 *             left (its low byte). In hi-res, each has one more bit below.
 */
static inline void _LineStep(uint32_t one) {
    const int longer = ((blt.source >> 9) & 0xFF) * 2 + ((blt.source >> 17) & 1),shorter = blt.step & 0x1FF;
    int left = (int)(blt.source & 0x1FF) - shorter;
    const bool both = left < 0;
    if (both) left += longer;
    blt.source = (blt.source & ~0x1FFu) | (left & 0x1FF);
    if (both || (blt.mode & M_YFRAC)) blt.destination = _Add(blt.destination,one,blt.mode & M_SSIGN);
    if (both || !(blt.mode & M_YFRAC)) blt.destination = _Add(blt.destination,LINE_DOWN,blt.mode & M_DSIGN);
}

/**
 * @brief      Is the write not to be done? [38, 62]
 */
static inline bool _Inhibit(uint8_t s,uint8_t d,bool high) {
    if ((blt.mode & M_CMPBIT) && !((blt.sourceData >> ((8 - blt.count) & 7)) & 1)) return true;
    const uint8_t l = blt.logic;
    if (!(l & 15)) return false;
    if (blt.mode & M_HIRES) {                                                       // Only this pixel's half
        const int shift = high ? 4 : 0;
        s = (s >> shift) & 15;d = (d >> shift) & 15;
    }
    if ((l & L_CMPBEQ) && s == d) return true;
    const int sp = (blt.mode & M_HIRES) ? s >> 3 : s >> 6,dp = (blt.mode & M_HIRES) ? d >> 3 : d >> 6;
    return ((l & L_CMPLT) && dp < sp) || ((l & L_CMPEQ) && dp == sp) || ((l & L_CMPGT) && dp > sp);
}

static inline uint8_t _Logic(uint8_t s,uint8_t d) {
    const uint8_t l = blt.logic;
    return ((l & 0x80) ? (s & d) : 0) | ((l & 0x40) ? (s & ~d) : 0) | ((l & 0x20) ? (~s & d) : 0) | ((l & 0x10) ? (~s & ~d) : 0);
}

/**
 * @brief      One pixel : read what the loop type says, and write.
 */
static inline int _Pixel(void) {
    const bool hires = (blt.mode & M_HIRES) != 0,line = (blt.command & C_LINDR) != 0;
    const uint32_t one = hires ? 1 : 2;
    const int type = (blt.command >> 5) & 3;
    int clocks = 0;
    if (type == 0) { blt.destinationData = MEMRead(blt.destination >> 1);clocks = CYCLE; }
    bool swap = false;                                                              // The source's other half is wanted
    if (type < 2 || (type == 3 && !blt.sourceRead)) {
        clocks += CYCLE;blt.sourceRead = true;
        if (line) blt.destinationData = MEMRead(blt.destination >> 1);              // It reads the point [54].
        else if (blt.mode & M_LKUP) blt.sourceData = MEMRead(((blt.source >> 1) & 0xFFF00) | blt.destinationData);
        else {
            blt.sourceData = MEMRead(blt.source >> 1);
            swap = hires && ((blt.source ^ blt.destination) & 1);
            blt.source = _Add(blt.source,one,blt.mode & M_SSIGN);
        }
    }
    const uint8_t s = swap ? (uint8_t)((blt.sourceData << 4) | (blt.sourceData >> 4)) : blt.sourceData,d = blt.destinationData;
    if (type != 2 && _Inhibit(s,d,blt.destination & 1)) {
        clocks += IDLE;
        if (blt.command & C_COLST) { blt.running = false;blt.collided = true;return clocks; }
    } else {
        uint8_t r = _Logic(s,d);
        if (hires) { const uint8_t mask = (blt.destination & 1) ? 0xF0 : 0x0F;r = (r & mask) | (d & ~mask); }
        MEMWrite(blt.destination >> 1,r);
        clocks += CYCLE;blt.writes++;
    }
    return clocks;
}

static inline int _Advance(void) {
    const uint32_t one = (blt.mode & M_HIRES) ? 1 : 2;
    if (blt.command & C_LINDR) _LineStep(one);
    else blt.destination = _Add(blt.destination,one,blt.mode & M_DSIGN);
    return (--blt.count == 0) ? _Outer() : 0;
}

/**
 * @brief      Quickly, several pixels of a lo-res fill or copy : going up, with nothing to compare.
 *
 * @return     How many clocks, 0 if it isn't one of those
 */
static inline int _Quick(int clocks) {
    const int type = (blt.command >> 5) & 3;
    if ((blt.command & C_LINDR) || (type != 1 && type != 2)) return 0;
    if (blt.mode & (M_CMPBIT | M_HIRES | M_LKUP | M_DSIGN | M_SSIGN)) return 0;
    const uint32_t d = blt.destination >> 1,s = blt.source >> 1;
    const int each = (type == 1) ? 2 * CYCLE : CYCLE;
    int n = (clocks + each - 1) / each;
    if (n > blt.count) n = blt.count;
    if (n > (int)(0x4000 - (d & 0x3FFF))) n = 0x4000 - (d & 0x3FFF);                // Not over the end of a page
    uint8_t *to = flareMemory.write[d >> 14] + (d & 0x3FFF);
    if (type == 2) memset(to,_Logic(blt.sourceData,blt.destinationData),n);
    else {
        if ((blt.logic & 0x0F) || (blt.logic & 0xF0) != 0xC0) return 0;             // Only a plain copy
        if (n > (int)(0x4000 - (s & 0x3FFF))) n = 0x4000 - (s & 0x3FFF);
        const uint8_t *from = flareMemory.read[s >> 14] + (s & 0x3FFF);
        for (int i = 0;i < n;i++) to[i] = from[i];                                  // In order, as they can overlap
        blt.sourceData = from[n - 1];blt.sourceRead = true;
        blt.source = _Add(blt.source,n * 2,false);
    }
    blt.destination = _Add(blt.destination,n * 2,false);
    blt.count -= n;blt.writes += n;
    return n * each + ((blt.count == 0) ? _Outer() : 0);
}

int KEEPINRAM(BLTExecute)(int clocks) {
    int used = 0;
    while (used < clocks && blt.running) {
        if (!blt.inside) { used += _Load();continue; }
        #ifndef BLITTER_SLOW                                                        // (The tests compare them.)
        const int quick = _Quick(clocks - used);
        if (quick != 0) { used += quick;continue; }
        #endif
        used += _Pixel();
        if (blt.collided) break;                                                    // The addresses are still the collision's.
        used += _Advance();
    }
    return used;
}

/**
 * @brief      The command port. After a collision, RUN goes on with what was stopped, and anything else
 *             gives it up [59].
 */
void BLTCommand(uint8_t command) {
    const bool resume = blt.collided && (command & C_RUN);
    blt.collided = false;blt.running = (command & C_RUN) != 0;
    if (resume) {                                                                   // On from the next pixel
        blt.command = (blt.command & ~C_COLST) | (command & C_COLST);
        _Advance();
        return;
    }
    blt.command = command;blt.inside = false;
}
