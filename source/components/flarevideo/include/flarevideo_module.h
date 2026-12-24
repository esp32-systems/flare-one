// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flarevideo_module.h
//      Purpose :   The Flare One's video chip.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

#define FVID_WIDTH      (512)                                                       // Hi-res pixels
#define FVID_HEIGHT     (256)
#define FVID_TOP        (33)                                                        // The vertical count of the first
#define FVID_LEFT       (120)                                                       // The horizontal count of the first

typedef struct {
    uint8_t     command1,command2,baud;
    uint8_t     border,transparent,magenta,yellow;                                  // Colours
    uint16_t    scroll;
    uint8_t     interrupt;                                                          // The low byte of its line
    bool        pending;                                                            // The interrupt has happened
    bool        hires;                                                              // For this line : it only changes between them
    uint16_t    penX,penY;                                                          // Where the light pen saw the beam
    bool        penSeen;
} FLAREVIDEO;

extern FLAREVIDEO fvid;

//
//      All that is needed to draw a line, so it can be done later.
//
typedef struct {
    int16_t     line;                                                               // 0 is the first of the picture
    uint8_t     hires;
    uint8_t     command2,border,transparent,magenta,yellow;
    uint32_t    palette;                                                            // Changes when any of fvidPalette does
    uint8_t     data[256];
} FVIDLINE;

extern uint32_t fvidPalette[256];                                                   // $RRGGBB, for each physical colour
extern uint32_t fvidPaletteChanges;
extern const uint32_t *fvidOutside;                                                 // The picture for genlock, 256 x 256, or NULL

void FVIDReset(void);
void FVIDWrite(uint8_t port,uint8_t data);                                          // 06 to 0F, but not 07's acknowledge
bool FVIDStartLine(int line);                                                       // true if it now interrupts
uint8_t FVIDBeam(int port,int x,int y);                                             // Ports 04 to 06. x and y are now
void FVIDCopyLine(int line,FVIDLINE *l);                                            // Copy what is needed of a line of the picture
void FVIDDrawLine(const FVIDLINE *l,uint32_t *to);                                  // Make 1024 pixels, 3 bytes each : 768 words
//
//      The palette board, at 50h. It changes the colours after everything else.
//
void FVIDPaletteWrite(int port,uint8_t data);                                       // 0 to 3
uint8_t FVIDPaletteRead(int port);
