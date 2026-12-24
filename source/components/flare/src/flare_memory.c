// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_memory.c
//      Purpose :   The Flare One's 1MB, the Z80's four banks, and the Z80.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The two screens are in internal RAM, as they are used the most. The rest is in PSRAM.
//      The Z80 is made here, so that its memory is quick : a bank is one pointer.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "flare_memory.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#define ALLOC_FAST(n)   heap_caps_malloc(n,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)
#define ALLOC_LARGE(n)  heap_caps_malloc(n,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#else
#define ALLOC_FAST(n)   malloc(n)
#define ALLOC_LARGE(n)  malloc(n)
#endif

FLAREMEMORY flareMemory;
static const FLAREPORTS *ports;

/**
 * @brief      Get the memory. Only done once.
 *
 * @param[in]  machinePorts  What the ports do
 *
 * @return     false if there isn't enough.
 */
bool MEMInitialise(const FLAREPORTS *machinePorts) {
    ports = machinePorts;
    if (flareMemory.read[0] != NULL) return true;
    uint8_t *rom = ALLOC_LARGE(FLARE_ROM_PAGES * FLARE_PAGE_SIZE);
    uint8_t *ram = ALLOC_LARGE((FLARE_PAGES - FLARE_RAM_PAGE) * FLARE_PAGE_SIZE);
    uint8_t *nowhere = ALLOC_LARGE(FLARE_PAGE_SIZE);
    uint8_t *screens[2] = { ALLOC_FAST(0x10000),ALLOC_FAST(0x10000) };
    if (rom == NULL || ram == NULL || nowhere == NULL || screens[0] == NULL || screens[1] == NULL) return false;
    memset(rom,0xFF,FLARE_ROM_PAGES * FLARE_PAGE_SIZE);
    memset(ram,0,(FLARE_PAGES - FLARE_RAM_PAGE) * FLARE_PAGE_SIZE);
    for (int i = 0;i < 2;i++) memset(screens[i],0,0x10000);
    for (int p = 0;p < FLARE_PAGES;p++) {
        uint8_t *at;
        if (p < FLARE_ROM_PAGES) at = rom + p * FLARE_PAGE_SIZE;
        else if (p < FLARE_RAM_PAGE) at = screens[(p - FLARE_SCREEN_PAGE) >> 2] + (p & 3) * FLARE_PAGE_SIZE;
        else at = ram + (p - FLARE_RAM_PAGE) * FLARE_PAGE_SIZE;
        flareMemory.read[p] = at;
        flareMemory.write[p] = (p < FLARE_ROM_PAGES) ? nowhere : at;
    }
    MEMReset();
    return true;
}

/**
 * @brief      Put a page in one of the Z80's banks.
 */
void KEEPINRAM(MEMSetBank)(int bank,uint8_t page) {
    page &= FLARE_PAGES - 1;
    flareMemory.bank[bank] = page;
    flareMemory.bankRead[bank] = (uintptr_t)flareMemory.read[page] - bank * FLARE_PAGE_SIZE;
    flareMemory.bankWrite[bank] = (uintptr_t)flareMemory.write[page] - bank * FLARE_PAGE_SIZE;
}

void MEMReset(void) {
    for (int i = 0;i < 4;i++) MEMSetBank(i,0);
}

void MEMLoad(uint32_t address,const uint8_t *data,uint32_t size) {
    while (size-- > 0) { flareMemory.read[(address >> 14) & 63][address & 0x3FFF] = *data++;address++; }
}

// *******************************************************************************************
//
//                                          The Z80
//
// *******************************************************************************************

static uint8_t KEEPINRAM(_In)(uint16_t p) {
    p &= 0xFF;
    return (p < 4) ? flareMemory.bank[p] : ports->read(p);
}
static void KEEPINRAM(_Out)(uint16_t p,uint8_t d) {
    p &= 0xFF;
    if (p < 4) MEMSetBank(p,d); else ports->write(p,d);
}

#define Z80_READ(a)     (*(const uint8_t *)(flareMemory.bankRead[(a) >> 14] + (a)))
#define Z80_WRITE(a,d)  { const uint16_t _a = (a);*(uint8_t *)(flareMemory.bankWrite[_a >> 14] + _a) = (d); }
#define Z80_FETCH(a)    Z80_READ(a)
#define Z80_M1(a)       Z80_READ(a)
#define Z80_IN(p)       _In(p)
#define Z80_OUT(p,d)    _Out(p,d)
#define Z80_IM()        {}
#define Z80_RETN()      {}
#define Z80_RETI()      {}
#define Z80_ACKNOWLEDGE() (0x00)                                                    // In IM 0 a NOP, or the ROM can't start (hardware.md)
#define Z80_PAGE_SHIFT  (14)
#define Z80_PAGES(p)    ((const uint8_t *)flareMemory.bankRead[p])
#define Z80_TRAPS       (0)
#ifndef CPU_DEBUGGER
#define Z80_NAME        Z80Execute
#endif
#include "z80_execute.h"
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
int KEEPINRAM(Z80Execute)(int cycles) { return DBGExecute(cycles); }                // It runs Z80ExecuteInstructions().
#endif
