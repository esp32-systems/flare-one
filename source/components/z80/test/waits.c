// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      waits.c
//      Purpose :   Test the Z80's wait states : each byte read or written is a T-state more.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Every instruction, with every prefix, is run on several sets of registers and flags, with
//      and without waits. The T-states must differ by how many bytes it really read and wrote,
//      counted here. So a mistake in z80gen.py's own counting is found.
//

#include <stdio.h>
#include <string.h>
#include "z80_module.h"

static uint8_t memory[0x10000];
static int accesses;

static uint8_t _Read(uint16_t a) { accesses++;return memory[a]; }
static void _Write(uint16_t a,uint8_t d) { accesses++;memory[a] = d; }

#define Z80_READ(a)         _Read(a)
#define Z80_WRITE(a,d)      _Write(a,d)
#define Z80_FETCH(a)        _Read(a)
#define Z80_M1(a)           _Read(a)
#define Z80_IN(p)           (0x5A)
#define Z80_OUT(p,d)        { (void)(p);(void)(d); }
#define Z80_IM()            {}
#define Z80_RETN()          {}
#define Z80_RETI()          {}
#define Z80_ACKNOWLEDGE()   (0xFF)
#include "z80_execute.h"

static int tests = 0,wrong = 0;

/**
 * @brief      Run what is at $1000 once.
 *
 * @return     T-states
 */
static int _Run(const uint8_t *code,int size,int set,bool waits,int irq) {
    for (int i = 0;i < 0x10000;i++) memory[i] = i * 7 + (i >> 8);
    memcpy(memory + 0x1000,code,size);
    Z80Reset();
    z80.pc = 0x1000;z80.sp.w = 0x8000;
    z80.af.w = (set & 1) ? 0x40FF : 0x4000;
    z80.bc.w = (set & 2) ? 0x0001 : 0x0203;                                         // The last of a block, or not
    z80.de.w = 0x5000;z80.hl.w = 0x6000;z80.ix.w = 0x7000;z80.iy.w = 0x7800;
    z80.waits = waits;
    z80.iff1 = true;z80.im = (irq == 2) ? 2 : 1;
    if (irq == 1 || irq == 2) Z80SetIRQ(true);
    if (irq == 3) Z80NMI();
    accesses = 0;
    return Z80ExecuteInstructions(1);
}

static void _Test(const uint8_t *code,int size,int irq) {
    for (int set = 0;set < 4;set++) {
        int plain = _Run(code,size,set,false,irq);
        int slow = _Run(code,size,set,true,irq);
        int seen = accesses + ((irq == 3) ? 1 : 0);                                 // (An NMI's opcode isn't really read here.)
        if ((code[0] == 0xDD || code[0] == 0xFD) && plain == 4) seen--;             // (Not indexed : it is read again next time.)
        tests++;
        if (slow - plain != seen) {
            wrong++;
            printf("%02X %02X %02X %02X set %d irq %d : %d and %d, but %d bytes\n",code[0],code[1],code[2],code[3],set,irq,plain,slow,seen);
        }
    }
}

int main(void) {
    static const uint8_t prefixes[7][3] = { { 0 },{ 0xCB },{ 0xED },{ 0xDD },{ 0xFD },{ 0xDD,0xCB,2 },{ 0xFD,0xCB,2 } };
    static const int sizes[7] = { 0,1,1,1,1,3,3 };
    for (int p = 0;p < 7;p++) {
        for (int op = 0;op < 256;op++) {
            if (sizes[p] == 0 && (op == 0xCB || op == 0xED || op == 0xDD || op == 0xFD)) continue;
            uint8_t code[8] = { 0 };
            memcpy(code,prefixes[p],3);
            code[sizes[p]] = op;code[sizes[p] + 1] = 0x10;code[sizes[p] + 2] = 0x20;
            _Test(code,8,0);
        }
    }
    static const uint8_t nop[8] = { 0 };
    for (int irq = 1;irq < 4;irq++) _Test(nop,8,irq);
    printf("%d tests, %d wrong\n",tests,wrong);
    return wrong != 0;
}
