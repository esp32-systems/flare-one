// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_memory.h
//      Purpose :   The Flare One's 1MB, and the Z80's four banks.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "z80_module.h"

#define FLARE_PAGES         (64)                                                    // Of 16K : 1MB
#define FLARE_PAGE_SIZE     (0x4000)
#define FLARE_ROM_PAGES     (8)                                                     // 00000-1FFFF
#define FLARE_SCREEN_PAGE   (8)                                                     // 20000 and 30000, 64K each
#define FLARE_RAM_PAGE      (16)                                                    // 40000 on

typedef struct {
    uint8_t *read[FLARE_PAGES];                                                     // Where each page is
    uint8_t *write[FLARE_PAGES];                                                    // The same, but a write to ROM goes nowhere
    uintptr_t bankRead[4],bankWrite[4];                                             // The Z80's : add its address to these
    uint8_t bank[4];                                                                // The page in each
} FLAREMEMORY;

extern FLAREMEMORY flareMemory;

typedef struct {                                                                    // The Z80's ports, but for the banks
    uint8_t (*read)(uint8_t port);
    void (*write)(uint8_t port,uint8_t data);
} FLAREPORTS;

bool MEMInitialise(const FLAREPORTS *ports);                                        // false : not enough memory
void MEMReset(void);                                                                // All four banks are page 0. RAM is kept.
void MEMSetBank(int bank,uint8_t page);
void MEMLoad(uint32_t address,const uint8_t *data,uint32_t size);                   // Anywhere, ROM too

//
//      By the address in the 1MB, as the blitter and DSP see it.
//
static inline uint8_t MEMRead(uint32_t a) { return flareMemory.read[(a >> 14) & 63][a & 0x3FFF]; }
static inline void MEMWrite(uint32_t a,uint8_t d) { flareMemory.write[(a >> 14) & 63][a & 0x3FFF] = d; }
