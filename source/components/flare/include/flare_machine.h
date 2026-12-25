// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_machine.h
//      Purpose :   The Flare One : everything but its chips.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "flare_memory.h"
#include "flarevideo_module.h"

#define FLARE_CLOCK     (11822983)                                                  // A second. The Z80 and DSP take 2 for each
#define FLARE_LINE      (757)                                                       // T-state, or instruction.
#define FLARE_LINES     (312)
#define FLARE_FRAME     (FLARE_LINE * FLARE_LINES)
#define FLARE_MAX_SPEED (16)

typedef struct {
    int         line;                                                               // The vertical count
    int         start;                                                              // The horizontal count when the Z80 was started
    int         skip;                                                               // A program changed the count by this
    bool        inBlitter;                                                          // It used the blitter in this line
    bool        interrupt;                                                          // The Z80's line, held by something
    bool        dspRunning;
    uint8_t     output;                                                             // Port 22
    uint32_t    frames;
} FLAREMACHINE;

extern FLAREMACHINE flare;

typedef struct {
    uint64_t    busy;                                                               // Microseconds, running it
    uint32_t    frames,drawn;
    int         outOfStep;                                                          // With the display, microseconds. -1 : not kept
} FLARESTATISTICS;

//      flare_machine.c
bool FLAREInitialise(void);                                                         // false if there isn't the memory
void FLARESetROMs(const uint8_t *rom0,const uint8_t *rom1);                         // 16K each. They are copied, then it is reset
void FLAREReset(void);
void FLARERunFrame(bool draw);
int FLAREBeamX(void);                                                               // The horizontal count now
void FLAREUpdateInterrupt(void);                                                    // Something that can interrupt has changed

//      flare_ports.c
extern const FLAREPORTS flarePorts;
void PRTReset(void);
void PRTRunDSP(int clock);                                                          // Up to this horizontal count
void PRTEndLine(void);                                                              // The count goes back to 0

//      flare_keyboard.c
void KEYReset(void);
void KEYLine(void);                                                                 // Each line
void KEYFrame(void);                                                                // Each frame
void KEYPress(uint8_t usbCode,bool isDown);                                         // Any task can call it
#define KEY_TYPE_WAIT   (31)                                                        // In what is typed : wait a second
void KEYType(const char *text);                                                     // Type it
bool KEYIsTyping(void);
void KEYSetJoystick(uint8_t bits);                                                  // 1 up, 2 down, 4 left, 8 right, 16 fire
void KEYHoldJoystick(uint8_t bits);                                                 // As well as that (control.py)
void KEYSetWheel(uint8_t horizontal,uint8_t vertical,uint8_t buttons);              // The Hitchhikers demo's controller
uint8_t KEYReadJoystick(void);                                                      // As port 22 has it
uint8_t KEYReadWheel(int port);
void KEYWriteWheel(uint8_t data);
uint8_t KEYReadData(void);                                                          // Port 18
uint8_t KEYReadStatus(void);                                                        // and 1C
void KEYWriteControl(uint8_t data);                                                 // and 1B
bool KEYInterrupts(void);

//      flare_load.c
void FLAREStart(uint16_t start);                                                    // Ready to run a program, not loaded yet
bool FLARELoad(const uint8_t *data,int size);                                       // An .FL1 program : load it and start it
bool FLARELoadFile(const char *name);                                               // From the storage

//      flare_sound.c
extern uint32_t fsndBreaks;                                                         // Times the sound has been broken
bool FSNDInitialise(int frequency);
void FSNDReset(void);
void FSNDLine(void);                                                                // Each line : take what the DSP has sent
void FSNDFill(int16_t *stereo,int frames);                                          // An SNDSOURCEFUNCTION
void FSNDGetLevels(int *left,int *right);

//      flare_run.c
bool FLAREUpdate(void);                                                             // Run a frame if it is time : true if it did
void FLARESetSpeed(int times);                                                      // 0 is flat out
int FLAREGetSpeed(void);
void FLAREPause(bool on);
bool FLAREIsPaused(void);
void FLARERunFrames(uint32_t frames);                                               // Then stop
uint32_t FLAREFramesLeft(void);
void FLAREDrawNextFrame(void);
FLARESTATISTICS *FLAREGetStatistics(void);

//      flare_video.c
bool VIDInitialise(void);
bool VIDReady(void);                                                                // All that was queued is drawn
void VIDFlush(void);                                                                // Wait for that
void VIDRedraw(void);                                                               // Draw lines that haven't changed too
void VIDStartFrame(bool draw);
void VIDEndLine(int line);
