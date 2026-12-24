// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flaredsp.c
//      Purpose :   The Flare One's DSP.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It is 16 bits, with 2K words each of program and data, and runs 5.91 million instructions a
//      second whatever else is happening. So this has to be quick.
//
//      Each instruction is decoded as it is loaded, into the address of the code which does it and
//      a pointer to its data. The real one fetches an instruction as it does the one before, and so
//      does this : "next" is the one after this, and "after" the one after that, which is what a jump
//      changes. So the instruction after a jump is always run.
//
//      Page numbers are of the guide. Where it says nothing, see documents/development/hardware.md.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "flare_memory.h"
#include "flaredsp_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#define ALLOC_FAST(n)   heap_caps_calloc(1,n,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)
#else
#define ALLOC_FAST(n)   calloc(1,n)
#endif

#define ADDRESS_MASK    (FDSP_WORDS - 1)

typedef struct {
    const void *code;                                                               // Where _Run() does it
    uint16_t *data;                                                                 // What it is done to
} DECODED;

FDSPSTATE fdsp;
uint16_t *fdspData;
FDSPOUTPUT *fdspOutput;

static uint16_t *program;                                                           // As it was loaded
static DECODED *decoded;                                                            // and decoded. There are two more, which go
static const void *const *codes;                                                    // back to the start.

static int _Run(int left);

// *******************************************************************************************
//
//                                      Loading and starting
//
// *******************************************************************************************

bool FDSPInitialise(void) {
    if (decoded == NULL) {
        fdspData = ALLOC_FAST(FDSP_WORDS * sizeof(uint16_t));
        program = ALLOC_FAST(FDSP_WORDS * sizeof(uint16_t));
        decoded = ALLOC_FAST((FDSP_WORDS + 2) * sizeof(DECODED));
        fdspOutput = ALLOC_FAST(FDSP_DAC_QUEUE * sizeof(FDSPOUTPUT));
        if (fdspData == NULL || program == NULL || decoded == NULL || fdspOutput == NULL) return false;
        _Run(-1);                                                                   // (It says where its code is.)
        for (int i = 0;i < FDSP_WORDS;i++) FDSPSetProgram(i,0x4800);                // NOP
        for (int i = 0;i < 2;i++) decoded[FDSP_WORDS + i] = (DECODED){ codes[32],fdspData };
    }
    FDSPReset();
    return true;
}

void FDSPReset(void) {
    memset(&fdsp,0,sizeof(fdsp));
    fdsp.delayPC = 1;
}

void FDSPSetProgram(uint16_t address,uint16_t instruction) {
    address &= ADDRESS_MASK;
    program[address] = instruction;
    decoded[address] = (DECODED){ codes[instruction >> 11],fdspData + (instruction & ADDRESS_MASK) };
}

uint16_t FDSPGetProgram(uint16_t address) { return program[address & ADDRESS_MASK]; }

void FDSPJump(uint16_t address) {
    fdsp.pc = address & ADDRESS_MASK;
    fdsp.delayPC = (address + 1) & ADDRESS_MASK;
}

int KEEPINRAM(FDSPExecute)(int instructions) {
    return (instructions > 0) ? _Run(instructions) : 0;
}

// *******************************************************************************************
//
//                                      Less usual things
//
// *******************************************************************************************

/**
 * @brief      Move a word to or from the machine's memory [28]. It takes a while in the real one, and no
 *             time here.
 */
static inline void _DMA(void) {
    fdsp.dmas++;
    const uint32_t a = ((uint32_t)fdsp.dma1 << 16) | (fdsp.dma0 & 0xFFFE);
    if (fdsp.dmaWrites) {
        uint8_t *p = flareMemory.write[a >> 14] + (a & 0x3FFF);
        p[0] = fdsp.dmd;p[1] = fdsp.dmd >> 8;
    } else {
        const uint8_t *p = flareMemory.read[a >> 14] + (a & 0x3FFF);
        fdsp.dmd = p[0] | (p[1] << 8);
    }
}

/**
 * @brief      A word to or from the Z80's port [31]. To the DSP only if the Z80 has just written one.
 */
static inline void _Intrude(void) {
    fdsp.intrudes++;
    uint16_t *p = fdspData + (fdsp.intrudeAddress & ADDRESS_MASK);
    if (fdsp.intrudeWrite) {
        *p = fdsp.intrudeData;
        fdsp.intrudeWrite = false;
        if (fdsp.intrudeStep) fdsp.intrudeAddress = (fdsp.intrudeAddress + 1) & ADDRESS_MASK;
    } else fdsp.intrudeData = *p;
}

static inline void _Output(uint32_t time,int16_t value,int side) {
    fdspOutput[fdsp.outputs++ & (FDSP_DAC_QUEUE - 1)] = (FDSPOUTPUT){ time,value,side };
}

// *******************************************************************************************
//
//                                      The instructions
//
// *******************************************************************************************

#define STEP()  { last = data;now = next;next = after++;data = now->data; }         // On to the next instruction
#define GO()    goto *now->code
#define NEXT    { if (--left <= 0) goto stopped;STEP();GO(); }

/**
 * @brief      Run some instructions.
 *
 * @param[in]  left  How many, or -1 to set codes[]
 *
 * @return     How many were.
 */
static int KEEPINRAM(_Run)(int left) {
    static const void *const labels[33] = {
        &&op_00,&&op_01,&&op_02,&&op_03,&&op_04,&&op_05,&&op_06,&&op_07,&&op_08,&&op_nop,&&op_0A,&&op_0B,&&op_0C,&&op_0D,&&op_0E,&&op_0F,
        &&op_10,&&op_11,&&op_12,&&op_13,&&op_14,&&op_15,&&op_16,&&op_17,&&op_18,&&op_nop,&&op_nop,&&op_nop,&&op_nop,&&op_1D,&&op_nop,&&op_1F,
        &&op_wrap };
    if (left < 0) { codes = labels;return 0; }

    const int wanted = left;
    const DECODED *now,*next = decoded + fdsp.pc,*after = decoded + fdsp.delayPC;
    uint16_t *data = fdspData + fdsp.last,*last;
    int32_t ax = fdsp.ax,az = fdsp.az;
    uint32_t carry = fdsp.carry,r;
    STEP();GO();

    op_00:  *data = fdsp.mz;NEXT;                                                   // MOV (nn),MZ0
    op_01:  *data = (int32_t)((uint32_t)fdsp.mz << 4) >> 20;fdsp.mz = 0;NEXT;       // MOV (nn),MZ1 : 12 bits, made 16. Clears it.
    op_02:  fdsp.mx = (int16_t)(*data << 4) >> 4;NEXT;                              // MOV MX,(nn) : 12 bits
    op_03:  fdsp.my = *data;                                                        // MOV MY,(nn) : and multiply
            fdsp.mz = (uint32_t)fdsp.mz + (uint32_t)(fdsp.mx * fdsp.my);NEXT;
    op_04:  *data = 0;NEXT;                                                         // MOV (nn),CMPR : no sound comes in
    op_05:  fdsp.dma0 = *data;_DMA();NEXT;                                          // MOV DMA0,(nn) : and start it
    op_06:  fdsp.dma1 = *data & 15;NEXT;                                            // MOV DMA1,(nn)
    op_07:  fdsp.dmd = *data;fdsp.dmaWrites = true;NEXT;                            // MOV DMD,(nn)
    op_08:  *data = fdsp.dmd;fdsp.dmaWrites = false;NEXT;                           // MOV (nn),DMD
    op_nop: NEXT;                                                                   // 09, 1C and 1E. 19-1B : see op_18
    op_0A:  *data = fdsp.intrudeAddress;NEXT;                                       // MOV (nn),INTRA
    op_0B:                                                                          // OFFSET : the next one's address is the
            {                                                                       // data that the last one used.
                uint16_t *const from = fdspData + (*last & ADDRESS_MASK);
                last = data;data = from;
            }
            left--;now = next;next = after++;GO();
    op_0C:  *data = (next - decoded) & ADDRESS_MASK;NEXT;                           // MOV (nn),PC
    op_0D:  ax = (int16_t)*data;NEXT;                                               // MOV AX,(nn)
    op_0E:  *data = ax;NEXT;                                                        // MOV (nn),AX
    op_0F:  *data = az;NEXT;                                                        // MOV (nn),AZ
    op_10:  r = (uint16_t)ax + *data;az = r;carry = r >> 16;NEXT;                   // ADD (nn)
    op_11:  r = (uint16_t)ax - *data;az = r;carry = r >> 31;NEXT;                   // SUB (nn) : carry is a borrow
    op_12:  az = ax & *data;NEXT;                                                   // AND (nn)
    op_13:  az = ax | *data;NEXT;                                                   // OR (nn)
    op_14:  r = (uint16_t)ax + *data + carry;az = r;carry = r >> 16;NEXT;           // ADC (nn)
    op_15:  r = (uint16_t)ax - *data - carry;az = r;carry = r >> 31;NEXT;           // SBC (nn)
    op_16:  r = (carry ? 0 : (uint16_t)ax) + *data;az = r;carry = r >> 16;NEXT;     // ADinC (nn)
    op_17:  az = *data;NEXT;                                                        // MOV AZ,(nn)
    op_18:                                                                          // MOV DAC0,(nn) : the instruction after it
        {                                                                           // says which side. 19 to 1B don't work on
            const int op = program[(next - decoded) & ADDRESS_MASK] >> 11;          // the real one.
            if (op == 0x09) _Output(fdsp.total + wanted - left,*data,FDSP_LEFT);
            if (op == 0x1E) _Output(fdsp.total + wanted - left,*data,FDSP_RIGHT);
            NEXT;
        }
    op_1D:  after = decoded + (*data & ADDRESS_MASK);NEXT;                          // MOV PC,(nn) : a jump, after the next one
    op_1F:  _Intrude();NEXT;                                                        // INTRUDE
    op_wrap:                                                                        // Past the end : go on from the start,
            if (next > decoded + FDSP_WORDS) { next = decoded + 1;after = decoded + 2; } // unless there has been a jump.
            now = decoded;data = now->data;GO();

    stopped:
    fdsp.pc = (next - decoded) & ADDRESS_MASK;fdsp.delayPC = (after - decoded) & ADDRESS_MASK;
    fdsp.last = data - fdspData;
    fdsp.ax = ax;fdsp.az = az;fdsp.carry = carry;
    fdsp.total += wanted - left;
    return wanted - left;
}
