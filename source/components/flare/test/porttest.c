// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      porttest.c
//      Purpose :   Test the Z80 reading and writing the DSP's memory while the DSP is running.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Words are read and written at random, by ports 10 to 12, waiting each time until the status says
//      it is ready, as the guide says to [32]. The DSP has an INTRUDE every so often, and sometimes a DMA.
//      Every word read should be what is there, and all the memory should be right at the end.
//

#include <stdio.h>
#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "storage_module.h"
#include "flare_machine.h"
#include "flaredsp_module.h"

#define PROGRAMS    (400)
#define TRANSFERS   (300)                                                           // In each
#define WORDS       (2046)                                                          // The last two are the program's

enum { ADDRESS,READ,READNEXT,WRITE,WRITENEXT };

static uint8_t rom[FLARE_PAGE_SIZE * 2];
static uint16_t model[WORDS];
static int tests = 0,wrong = 0;

static void _Check(bool right,const char *what,int program,int at) {
    tests++;
    if (!right && wrong++ < 10) printf("Program %d : %s at %03X is wrong\n",program,what,at);
}

/**
 * @brief      The time of an instruction or a few of the Z80's
 */
static void _Pass(int clocks) {
    flare.start += clocks;
    while (flare.start >= FLARE_LINE) { PRTRunDSP(FLARE_LINE);PRTEndLine();flare.start -= FLARE_LINE; }
}

static uint8_t _In(uint8_t port) { _Pass(22 + rand() % 60);return flarePorts.read(port); }
static void _Out(uint8_t port,uint8_t data) { _Pass(22 + rand() % 60);flarePorts.write(port,data); }
static int _InWord(uint8_t port) { int low = _In(port);return low | (_In(port) << 8); }
static void _OutWord(uint8_t port,uint16_t data) { _Out(port,data);_Out(port,data >> 8); }

static bool _Ready(void) {
    for (int i = 0;i < 20000;i++) if ((_In(0x14) & 7) == 0) return true;
    return false;
}

static void _Program(int n) {
    srand(n + 1);
    FLAREReset();z80.elapsed = 0;flare.start = 0;
    _Out(0x14,2);                                                                   // Stop
    const int length = 4 + rand() % ((n & 1) ? 600 : 20);
    for (int i = 0;i < FDSP_WORDS;i++) FDSPSetProgram(i,0x4800);                    // NOP
    FDSPSetProgram(0,0xF800);                                                       // INTRUDE
    if (n % 3 == 0) FDSPSetProgram(2,0x2800 | (WORDS + 1));                         // MOV DMA0
    FDSPSetProgram(length + 1,0xE800 | WORDS);                                      // Back to the start
    for (int i = 0;i < WORDS;i++) model[i] = fdspData[i] = rand();
    fdspData[WORDS] = 0;fdspData[WORDS + 1] = 0x8000;
    FDSPJump(0);
    _Out(0x14,1);

    int at = rand() % 1000;
    _OutWord(0x12,at);
    for (int i = 0;i < TRANSFERS;i++) {
        const int what = rand() % 5;
        if (!_Ready()) { _Check(false,"the status",n,at);return; }
        if (what == ADDRESS) {
            at = rand() % 1000;_OutWord(0x12,at);
        } else if (what == READ || what == READNEXT) {
            _Check(_InWord(what == READ ? 0x10 : 0x11) == model[at],"a word read",n,at);
            if (what == READNEXT) at++;
        } else {
            model[at] = rand();
            _OutWord(what == WRITE ? 0x10 : 0x11,model[at]);
            if (what == WRITENEXT) at++;
        }
    }
    _Ready();
    int bad = -1;
    for (int i = 0;i < WORDS;i++) if (fdspData[i] != model[i]) bad = i;
    _Check(bad < 0,"the memory",n,bad);
}

int main(void) {
    if (!FLAREInitialise()) return 1;
    FLARESetROMs(rom,rom + FLARE_PAGE_SIZE);
    for (int i = 0;i < PROGRAMS;i++) _Program(i);
    printf("Ports : %d tests, %d wrong\n",tests,wrong);
    return wrong != 0;
}

// The display, the storage and the clock, which the others want and this doesn't use.
int32_t FSOpenMode(char *name,int mode) { return -1; }
int32_t FSSize(int32_t h) { return 0; }
int32_t FSClose(int32_t h) { return 0; }
void STGLoading(void) {}
int32_t FSRead(int32_t h,void *data,uint32_t size) { return 0; }
int32_t FSWrite(int32_t h,void *data,uint32_t size) { return 0; }
int32_t FSSeek(int32_t h,uint32_t position) { return 0; }
int32_t FSStatus(char *name,FSOBJECTINFO *info) { return -1; }
uint64_t COMClockMicroseconds(void) { return 0; }
bool DSPGetSync(uint64_t *at,uint32_t *period) { return false; }
uint8_t *DSPRowBuffer(void) { return NULL; }
void DSPRowOutput(uint8_t *row,int x,int width,int y,int rows) { }
