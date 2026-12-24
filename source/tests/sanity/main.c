// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The sanity check : can core 0 run the Z80, or the blitter, with the DSP ?
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      All of it is stopped at every line, as the real loop will be : 757 clocks, which is 378 or
//      379 T-states and DSP instructions. The sums are to see that the board does what the PC does.
//

#include <string.h>
#include "flare.h"
#include "flare_memory.h"
#include "flaredsp_module.h"

#define LINES           (15618)                                                     // About a second
#define LINE_NS         (64027)                                                     // 757 clocks of 11.823MHz

static uint8_t _Port(uint8_t p) { return 0xFF; }
static void _SetPort(uint8_t p,uint8_t d) { }
static const FLAREPORTS ports = { _Port,_SetPort };

// *******************************************************************************************
//
//                                          The programs
//
// *******************************************************************************************

/**
 * @brief      The Z80 : a loop which copies, adds and calls.
 */
static void _Ordinary(void) {
    static const uint8_t code[] = {
        0x21,0x00,0x40, 0x11,0x00,0x50, 0x01,0x40,0x00, 0xED,0xB0,                  //      LDIR 64 bytes
        0x21,0x00,0x40, 0x06,0x40,                                                  //      LD HL,$4000 : LD B,64
        0x7E,0x83,0x5F,0x77,0x23,0xCD,0x40,0x20, 0x10,0xF6,                         // l1:  LD A,(HL) ADD E LD E,A LD (HL),A INC HL CALL DJNZ
        0xC3,0x00,0x20 };
    static const uint8_t add[] = { 0xE5,0x19,0xE1,0xFE,0x20,0xD8,0x0C,0xC9 };       // PUSH HL ADD HL,DE POP HL CP 32 RET C INC C RET
    for (int i = 0;i < 4;i++) MEMSetBank(i,FLARE_RAM_PAGE + i);
    MEMLoad(0x42000,code,sizeof(code));MEMLoad(0x42040,add,sizeof(add));
    Z80Reset();z80.pc = 0x2000;z80.sp.w = 0x3000;z80.waits = true;
}

/**
 * @brief      The Z80 : 720K of code with no loops, in 45 pages, so little is in the cache.
 */
static void _Long(void) {
    static const uint8_t block[16] = { 0x7E,0x80,0x47,0x23,0x4E,0x79,0xA8,0x57,0x7A,0xB1,0x5F,0x70,0x13,0x0B,0x3C,0x00 };
    static const uint8_t end[] = { 0xC3,0x00,0x20 };                                // JP $2000
    static const uint8_t change[] = { 0xDB,0x01,0x3C,0xFE,0x40,0x20,0x02,0x3E,0x13, // IN A,(1) INC A CP 64 JR NZ,l1 LD A,19
        0xD3,0x01,0x21,0x00,0x80,0xC3,0x00,0x40 };                                  // l1:  OUT (1),A LD HL,$8000 JP $4000
    for (int i = 0;i < 4;i++) MEMSetBank(i,FLARE_RAM_PAGE + i);
    MEMSetBank(1,19);MEMSetBank(2,17);MEMSetBank(3,18);
    for (int p = 19;p < 64;p++) {
        for (int i = 0;i < 0x4000;i += 16) MEMLoad(p * 0x4000 + i,block,16);
        MEMLoad(p * 0x4000 + 0x3FF0,end,sizeof(end));
    }
    MEMLoad(0x42000,change,sizeof(change));
    Z80Reset();z80.pc = 0x4000;z80.sp.w = 0x3000;z80.hl.w = 0x8000;z80.waits = true;
}

enum { MZ0_,MZ1_,LMX,LMY,CMPR,DMA0,DMA1,LDMD,SDMD,NOP,INTRA,OFFSET,SPC,LAX,SAX,SAZ,ADD,SUB,AND,OR,ADC,SBC,ADINC,LAZ,DAC0,
       DAC1,DAC2,DAC12,NOPA,JUMP,NOPR,INTRUDE };
#define I(op,a) (uint16_t)(((op) << 11) | (a))

/**
 * @brief      The DSP : eight voices, each looked up in a table and multiplied by its volume, their sum
 *             sent to both sides. Then a word from memory, if it is to use the DMA. 90 or so instructions.
 */
static void _DSP(bool dma) {
    int n = 0;
    #define P(op,a) FDSPSetProgram(n++,I(op,a))
    FDSPReset();
    for (int i = 0;i < FDSP_WORDS;i++) { FDSPSetProgram(i,I(NOP,0));fdspData[i] = 0; }
    for (int i = 0;i < 1024;i++) fdspData[1024 + i] = i * 64;
    P(DMA1,3);
    for (int v = 0;v < 8;v++) {
        const int at = 16 + v * 4;                                                  // Position, step, volume
        fdspData[at] = v * 100;fdspData[at + 1] = 1 + v;fdspData[at + 2] = 200 + v * 10;
        P(LAX,at);P(ADD,at + 1);P(SAZ,at);P(LAX,at);P(AND,4);P(SAZ,5);P(LAX,5);P(OR,6);P(SAZ,7);
        P(LMX,at + 2);P(LAX,7);P(OFFSET,0);P(LMY,0);
    }
    fdspData[4] = 1023;fdspData[6] = 1024;fdspData[3] = 5;
    P(MZ1_,8);P(DAC0,8);P(NOP,0);P(INTRUDE,0);P(NOP,0);
    if (dma) {                                                                      // Read 50004 or so, write 60000 or so
        fdspData[9] = 0x0000;fdspData[10] = 2;
        P(LAX,9);P(ADD,10);P(SAZ,9);P(SDMD,11);P(DMA0,9);for (int i = 0;i < 10;i++) P(NOP,0);
        P(SDMD,12);P(LDMD,12);P(DMA0,9);
    }
    P(DAC0,8);P(NOPR,0);
    fdspData[13] = 0;P(JUMP,13);P(NOP,0);
}

//
//      Something like the blitter : read the destination and the source, look at the comparator, put them
//      through the logic unit, write. It can stop after any memory cycle.
//
static struct {
    uint32_t source,destination;
    int step,inner,outer,state;
    uint8_t s,d,logic,compare,pattern;
} blit;

static void _StartBlit(void) {
    memset(&blit,0,sizeof(blit));
    blit.source = 0x90000;blit.destination = 0x20000;blit.inner = 200;blit.outer = 200;blit.logic = 0xC;
}

static int KEEPINRAM(_Blit)(int clocks) {
    int left = clocks;
    while (left > 0) {
        left -= 4;
        switch (blit.state) {
            case 0:
                blit.d = MEMRead(blit.destination);blit.state = 1;break;
            case 1:
                blit.s = MEMRead(blit.source);
                blit.source = (blit.source & 0xF0000) | ((blit.source + 1) & 0xFFFF);
                blit.state = 2;break;
            case 2: {
                const uint8_t s = blit.s,d = blit.d,l = blit.logic;
                bool inhibit = false;
                if (blit.compare & 7) {
                    if ((blit.compare & 1) && (d >> 6) < (s >> 6)) inhibit = true;
                    if ((blit.compare & 2) && (d >> 6) == (s >> 6)) inhibit = true;
                    if ((blit.compare & 4) && (d >> 6) > (s >> 6)) inhibit = true;
                }
                if ((blit.compare & 8) && d == s) inhibit = true;
                uint8_t out = 0;
                if (l & 1) out |= ~s & ~d;
                if (l & 2) out |= ~s & d;
                if (l & 4) out |= s & ~d;
                if (l & 8) out |= s & d;
                if (!inhibit) MEMWrite(blit.destination,out);
                blit.destination = (blit.destination & 0xF0000) | ((blit.destination + 1) & 0xFFFF);
                blit.state = 0;
                if (--blit.inner == 0) {
                    blit.inner = 200;
                    blit.destination = (blit.destination & 0xF0000) | ((blit.destination + 56) & 0xFFFF);
                    if (--blit.outer == 0) { blit.outer = 200;blit.compare ^= 8; }
                }
                break;
            }
        }
    }
    return clocks - left;
}

// *******************************************************************************************
//
//                                          Timing them
//
// *******************************************************************************************

enum { NOTHING,ORDINARY,LONG,BLIT };

static uint32_t _Sum(void) {
    uint32_t sum = z80.pc + fdsp.pc;
    for (uint32_t a = 0x20000;a < 0x100000;a++) sum = sum * 31 + MEMRead(a);
    for (int i = 0;i < FDSP_WORDS;i++) sum = sum * 31 + fdspData[i];
    return sum;
}

/**
 * @brief      Run something and the DSP, or either, for a second's worth of lines.
 *
 * @param[in]  what  What has the bus
 * @param[in]  dsp   0 none, 1, 2 with DMA
 */
static void _Time(const char *name,int what,int dsp) {
    for (uint32_t a = 0x20000;a < 0x100000;a++) MEMWrite(a,(a * 7 + (a >> 8)) & 0x7F);
    fdsp.pc = z80.pc = 0;for (int i = 0;i < FDSP_WORDS;i++) fdspData[i] = 0;
    z80.totalCycles = 0;
    if (what == ORDINARY) _Ordinary();
    if (what == LONG) _Long();
    if (what == BLIT) _StartBlit();
    if (dsp != 0) _DSP(dsp == 2);
    int bus = 0,signal = 0,worst = 0;                                               // What is left over goes to the next line
    const uint64_t start = COMClockMicroseconds();
    uint64_t before = start;
    for (int line = 0;line < LINES;line++) {
        const int t = 378 + (line & 1);
        bus += t;signal += t;
        if (what == ORDINARY || what == LONG) bus -= Z80Execute(bus);
        if (what == BLIT) bus -= _Blit(bus * 2) / 2;
        if (dsp != 0) signal -= FDSPExecute(signal);
        if ((line & 15) == 15) {
            const uint64_t now = COMClockMicroseconds();
            if ((int)(now - before) > worst) worst = now - before;
            before = now;
        }
    }
    const uint32_t us = COMClockMicroseconds() - start;
    const uint32_t each = (uint64_t)us * 1000 / LINES;                              // Nanoseconds a line
    LOG("SANITY %-28s : %2u.%u%% of core 0, worst %2u%%  (%08X)",name,(unsigned)(each * 100 / LINE_NS),(unsigned)(each * 1000 / LINE_NS % 10),
                (unsigned)(worst * 100 / (16 * 64)),(unsigned)_Sum());
}

/**
 * @brief      The Z80 with nothing to stop it.
 */
static void _FlatOut(const char *name,int what) {
    if (what == ORDINARY) _Ordinary(); else _Long();
    const int total = 24 * 1000 * 1000;
    const uint64_t start = COMClockMicroseconds();
    const int done = Z80Execute(total);
    const uint32_t us = COMClockMicroseconds() - start;
    LOG("SANITY %-28s : %u.%uMHz flat out",name,(unsigned)(done / us),(unsigned)((uint64_t)done * 10 / us % 10));
}

int MAINPROGRAM(void) {
    DSPInitialise();
    if (!MEMInitialise(&ports) || !FDSPInitialise()) { LOG("SANITY not enough memory");return 1; }
    while (COMAppRunning()) {
        LOG("SANITY start, %u bytes free",(unsigned)COMGetFreeSystemMemory());
        _FlatOut("Z80, ordinary",ORDINARY);
        _FlatOut("Z80, 720K of code",LONG);
        _Time("Z80, ordinary",ORDINARY,0);
        _Time("Z80, 720K of code",LONG,0);
        _Time("Blitter",BLIT,0);
        _Time("DSP",NOTHING,1);
        _Time("DSP with DMA",NOTHING,2);
        _Time("Z80, ordinary, and DSP",ORDINARY,1);
        _Time("Z80, 720K, and DSP with DMA",LONG,2);
        _Time("Blitter, and DSP",BLIT,1);
        _Time("Blitter, and DSP with DMA",BLIT,2);
        LOG("SANITY end");
        #ifdef RUNTIME
        return 0;
        #endif
        for (int i = 0;i < 100 && COMAppRunning();i++) { COMUpdate();COMWait(10); }
    }
    return 0;
}
