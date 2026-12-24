// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flareblit_module.h
//      Purpose :   The Flare One's blitter.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    bool        running;                                                            // It has a command to do, or is in one
    bool        collided;                                                           // Stopped by a collision, so can go on
    bool        inside;                                                             // In the inner loop (else a command is next)
    uint8_t     command,mode,logic,outer,inner,pattern;                             // As the program had them
    uint32_t    step;                                                               // These three count half bytes : the
    uint32_t    source,destination;                                                 // address is 20 bits, then the half
    uint32_t    program;                                                            // An address of a byte
    int         count;                                                              // Left in this inner loop
    bool        sourceRead;                                                         // Loop type 3 has read its source
    uint8_t     sourceData,destinationData;                                         // The two data registers
    uint32_t    commands,writes;                                                    // Ever, for control.py and the debugger
} FLAREBLITTER;

extern FLAREBLITTER blt;

void BLTReset(void);
void BLTSetProgram(int byte,uint8_t data);                                          // Ports 18-1A : 0 low, 1 middle, 2 high
void BLTCommand(uint8_t command);                                                   // Port 20 : start, or go on after a collision
int BLTExecute(int clocks);                                                         // Run for at least that long, unless it stops.
                                                                                    // Returns how long it was, in 11.82MHz clocks
