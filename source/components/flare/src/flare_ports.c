// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_ports.c
//      Purpose :   The Z80's ports : which chip each belongs to.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The four banks, ports 0 to 3, are in flare_memory.c, as they have to be quick.
//

#include "common_module.h"
#include "flare_machine.h"
#include "flareblit_module.h"
#include "flaredsp_module.h"
#include "wd1770_module.h"

static int dspClock = 0;                                                            // How far the DSP has run in this line
static bool second[8];                                                              // The next byte is the high one : of ports 10-17
static uint16_t word;                                                               // The one before it
static bool waiting = false;                                                        // The address changed, so a word is to be fetched
static uint32_t since;                                                              // by the first INTRUDE after this many
static bool seenIn[256],seenOut[256];                                               // Ports with nothing there

void PRTReset(void) {
    dspClock = 0;waiting = false;
    for (int i = 0;i < 8;i++) second[i] = false;
}

// *******************************************************************************************
//
//                                          The DSP's
//
// *******************************************************************************************

void KEEPINRAM(PRTRunDSP)(int clock) {
    if (clock <= dspClock) return;
    const int n = (clock - dspClock + 1) / 2;
    dspClock += (flare.dspRunning ? FDSPExecute(n) : n) * 2;
}
void KEEPINRAM(PRTEndLine)(void) { dspClock -= FLARE_LINE; }

/**
 * @brief      The next word at the data port, or one that has been written. With the DSP stopped there is no INTRUDE to
 *             do it, and the demo loads its data like that, so it is done at once.
 */
static void _Direct(void) {
    if (flare.dspRunning) return;
    uint16_t *p = fdspData + (fdsp.intrudeAddress & (FDSP_WORDS - 1));
    if (fdsp.intrudeWrite) {
        *p = fdsp.intrudeData;fdsp.intrudeWrite = false;
        if (fdsp.intrudeStep) fdsp.intrudeAddress = (fdsp.intrudeAddress + 1) & (FDSP_WORDS - 1);
    } else fdsp.intrudeData = *p;
}

static void _WriteDSP(int port,uint8_t data) {
    PRTRunDSP(FLAREBeamX());
    if (port == 4) {
        if (data == 1 || (data & 1)) { flare.dspRunning = true;return; }
        if (!flare.dspRunning) FDSPExecute(1);                                      // A single step [32]
        flare.dspRunning = false;waiting = false;
        if (fdsp.intrudeWrite) _Direct();
        return;
    }
    const bool high = second[port];
    second[port] = !high;
    if (!high) { word = data;return; }
    word |= data << 8;
    switch (port) {
        case 0: case 1:
            fdsp.intrudeData = word;fdsp.intrudeWrite = true;fdsp.intrudeStep = port == 1;
            if (port == 1) { waiting = flare.dspRunning;since = fdsp.intrudes + 1; } // One stores it, the next fetches the new one [31]
            _Direct();
            break;
        case 2:
            fdsp.intrudeAddress = word & (FDSP_WORDS - 1);
            waiting = flare.dspRunning;since = fdsp.intrudes;
            _Direct();
            break;
        case 3:                                                                     // Program : only when it is stopped
            if (!flare.dspRunning) { FDSPSetProgram(fdsp.pc,word);FDSPJump(fdsp.pc + 1); }
            break;
        case 5:
            FDSPJump(word);
            break;
    }
}

/**
 * @brief      Bits 0 to 2 are 0 when the Z80 can use the data port : 0, half a word has gone, 1, one is waiting to be
 *             taken, 2, the address has changed and the word there hasn't been fetched yet [32].
 */
static uint8_t _DSPStatus(void) {
    if (waiting && (int32_t)(fdsp.intrudes - since) > 0) waiting = false;
    return (second[0] || second[1] ? 1 : 0) | (fdsp.intrudeWrite ? 2 : 0) | (waiting ? 4 : 0) | (flare.dspRunning ? 8 : 0);
}

static uint8_t _ReadDSP(int port) {
    PRTRunDSP(FLAREBeamX());
    if (port == 4) return _DSPStatus();
    if (port > 5) return 0xFF;
    const bool high = second[port];
    second[port] = !high;
    if (high) return word >> 8;
    switch (port) {
        case 0: case 1:
            word = fdsp.intrudeData;
            if (port == 1) {                                                        // On to the next
                fdsp.intrudeAddress = (fdsp.intrudeAddress + 1) & (FDSP_WORDS - 1);
                waiting = flare.dspRunning;since = fdsp.intrudes;
                _Direct();
            }
            break;
        case 2: word = fdsp.intrudeAddress;break;
        case 3: word = FDSPGetProgram(fdsp.pc);if (!flare.dspRunning) FDSPJump(fdsp.pc + 1);break;
        case 5: word = fdsp.pc;break;
    }
    return word;
}

// *******************************************************************************************
//
//                                          The others
//
// *******************************************************************************************

/**
 * @brief      The 6850s, with nothing plugged in : ready to send, and nothing has come.
 */
static uint8_t _ReadUART(int port) { return ((port & 3) == 2) ? 0x02 : 0x00; }

/**
 * @brief      The general output : the disk's drive and side, and which screen the blitter's is.
 */
static void _Output(uint8_t data) {
    flare.output = data;
    FDCSelect((data & 2) ? 0 : (data & 4) ? 1 : -1,(data >> 3) & 1);
}

static void _Count(uint8_t port,uint8_t data) {
    if (port == 0x05) flare.line = data | ((fvid.command1 & 0x20) << 3);            // Vertical
    else {                                                                          // Horizontal
        int to = data | ((fvid.command1 & 0x18) << 5);
        if (to >= FLARE_LINE) to = FLARE_LINE - 1;
        flare.skip += to - FLAREBeamX();
        z80.stop = true;
    }
}

static uint8_t KEEPINRAM(_Read)(uint8_t port) {
    switch (port) {
        case 0x04: case 0x05: case 0x06:
            return FVIDBeam(port,FLAREBeamX() % FLARE_LINE,flare.line);
        case 0x07:
            fvid.pending = false;FLAREUpdateInterrupt();
            return 0;
        case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15:
            return _ReadDSP(port - 0x10);
        case 0x18:  return KEYReadData();
        case 0x1C:  return KEYReadStatus();
        case 0x20:  return blt.destination >> 1;
        case 0x21:  return blt.destination >> 9;
        case 0x22:  return 0xC0 | (FDCIsReady() ? 0 : 0x20) | KEYReadJoystick();
        case 0x30: case 0x31: case 0x32: case 0x33:
            return FDCRead(port - 0x30);
        case 0x50: case 0x51: case 0x52: case 0x53:
            return FVIDPaletteRead(port - 0x50);
        case 0xA0: case 0xE0:
            return KEYReadWheel(port);
    }
    if (port >= 0x24 && port < 0x30) return _ReadUART(port);
    if (!seenIn[port]) { seenIn[port] = true;LOG("Port %02X read at %04X : nothing is there",port,z80.pc); }
    return 0xFF;
}

static void KEEPINRAM(_Write)(uint8_t port,uint8_t data) {
    switch (port) {
        case 0x04: case 0x05:   _Count(port,data);return;
        case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B: case 0x0C: case 0x0D: case 0x0E: case 0x0F:
            FVIDWrite(port,data);return;
        case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15:
            _WriteDSP(port - 0x10,data);return;
        case 0x18: case 0x19: case 0x1A:
            BLTSetProgram(port - 0x18,data);return;
        case 0x1B:  KEYWriteControl(data);return;
        case 0x20:
            BLTCommand(data);
            if (blt.running && !flare.interrupt) z80.stop = true;                   // It has the bus after this instruction.
            return;
        case 0x22:  _Output(data);return;
        case 0x30: case 0x31: case 0x32: case 0x33:
            FDCWrite(port - 0x30,data);return;
        case 0x50: case 0x51: case 0x52: case 0x53:
            if (port == 0x51) VIDFlush();                                           // The lines before it have the old colour.
            FVIDPaletteWrite(port - 0x50,data);return;
        case 0xE0:  KEYWriteWheel(data);return;
        case 0xC0:  return;                                                         // The demo's chair, which moved
    }
    if (port >= 0x24 && port < 0x30) return;                                        // UARTs : sent to nobody
    if (!seenOut[port]) { seenOut[port] = true;LOG("Port %02X written with %02X at %04X : nothing is there",port,data,z80.pc); }
}

const FLAREPORTS flarePorts = { _Read,_Write };
