// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flaredsp_module.h
//      Purpose :   The Flare One's DSP.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Its names start FDSP, as DSP is the display.
//

#pragma once

#include <stdint.h>
#include <stdbool.h>

#define FDSP_WORDS          (2048)                                                  // Of program, and of data
#define FDSP_DAC_QUEUE      (1024)                                                  // A power of 2

enum { FDSP_LEFT = 1,FDSP_RIGHT = 2 };

typedef struct {
    uint32_t time;                                                                  // Which instruction, by fdsp.total
    int16_t value;
    uint8_t side;                                                                   // FDSP_LEFT or FDSP_RIGHT
} FDSPOUTPUT;

typedef struct {
    int16_t     ax,az;
    int32_t     mz;                                                                 // The multiplier's result : 28 bits of it count
    int16_t     mx,my;
    uint8_t     carry;                                                              // 0 or 1
    uint8_t     dma1;                                                               // The top 4 bits of its address
    bool        dmaWrites;                                                          // DMD was written last, not read
    uint16_t    dma0,dmd;
    uint16_t    pc,delayPC;                                                         // The next instruction, and the one after it
    uint16_t    last;                                                               // The address the last instruction used
    uint16_t    intrudeAddress,intrudeData;
    bool        intrudeWrite;                                                       // The Z80 has written a word
    bool        intrudeStep;                                                        // Add 1 to the address afterwards
    uint32_t    total;                                                              // Instructions run
    uint32_t    outputs;                                                            // Values sent to the DAC, ever
    uint32_t    dmas,intrudes;                                                      // How many of each, ever
} FDSPSTATE;

extern FDSPSTATE fdsp;
extern uint16_t *fdspData;                                                          // The data RAM
extern FDSPOUTPUT *fdspOutput;                                                      // [n & (FDSP_DAC_QUEUE - 1)]

bool FDSPInitialise(void);                                                          // false : not enough memory
void FDSPReset(void);                                                               // The registers, not the RAM
void FDSPSetProgram(uint16_t address,uint16_t instruction);
uint16_t FDSPGetProgram(uint16_t address);
void FDSPJump(uint16_t address);                                                    // Set the program counter
int FDSPExecute(int instructions);                                                  // At least this many : returns how many. An
                                                                                    // OFFSET and the next can't be parted.
