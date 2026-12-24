// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dsptest.c
//      Purpose :   Test the DSP.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      First short programs, with answers worked out from the guide. Then random ones, run here and
//      by a model which is written as simply as it can be, and stopped in different places.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flare_memory.h"
#include "flaredsp_module.h"

enum { MZ0_,MZ1_,LMX,LMY,CMPR,DMA0,DMA1,LDMD,SDMD,NOP,INTRA,OFFSET,SPC,LAX,SAX,SAZ,ADD,SUB,AND,OR,ADC,SBC,ADINC,LAZ,DAC0,
       DAC1,DAC2,DAC12,NOPA,JUMP,NOPR,INTRUDE };
#define I(op,a) (uint16_t)(((op) << 11) | (a))

static uint8_t _Port(uint8_t p) { return 0xFF; }
static void _SetPort(uint8_t p,uint8_t d) { }
static const FLAREPORTS ports = { _Port,_SetPort };
static int tests = 0,wrong = 0;

static void _Is(const char *name,int value,int right) {
    tests++;
    if (value != right) { wrong++;printf("%s : %04X, not %04X\n",name,value,right); }
}

static void _Clear(void) {
    FDSPReset();
    for (int i = 0;i < FDSP_WORDS;i++) { fdspData[i] = 0;FDSPSetProgram(i,I(NOP,0)); }
}

static void _Load(const uint16_t *code,int count) {
    _Clear();
    for (int i = 0;i < count;i++) FDSPSetProgram(i,code[i]);
}
#define LOAD(...) { const uint16_t _c[] = { __VA_ARGS__ };_Load(_c,sizeof(_c) / 2); }

/**
 * @brief      An operation on AX and a word, after a carry.
 */
static void _ALU(const char *name,int op,int x,int y,int carry,int az,int carryAfter) {
    LOAD(I(LAX,1),I(ADD,2),I(LAX,3),I(op,4),I(SAZ,5));
    fdspData[1] = 0xFFFF;fdspData[2] = carry;fdspData[3] = x;fdspData[4] = y;         // (FFFF + 1 sets carry.)
    FDSPExecute(5);
    _Is(name,fdspData[5],az);_Is(name,fdsp.carry,carryAfter);
}

static void _Multiply(int x,int y,int high,int low) {
    LOAD(I(LMX,1),I(LMY,2),I(MZ0_,3),I(MZ1_,4),I(MZ0_,5));
    fdspData[1] = x;fdspData[2] = y;fdspData[5] = 1;
    FDSPExecute(5);
    _Is("MZ0",fdspData[3],low);_Is("MZ1",fdspData[4],high);_Is("MZ cleared",fdspData[5],0);
}

static void _Worked(void) {
    _ALU("ADD",ADD,0x1234,0x1111,1,0x2345,0);_ALU("ADD",ADD,0xFFFF,0x0001,0,0x0000,1);
    _ALU("SUB",SUB,0x0005,0x0003,1,0x0002,0);_ALU("SUB",SUB,0x0003,0x0005,0,0xFFFE,1);
    _ALU("AND",AND,0xF0F0,0xFF00,1,0xF000,1);_ALU("OR",OR,0xF0F0,0x0F00,0,0xFFF0,0);
    _ALU("ADC",ADC,0x0001,0x0002,1,0x0004,0);_ALU("ADC",ADC,0xFFFF,0x0000,1,0x0000,1);_ALU("ADC",ADC,0x0001,0x0002,0,0x0003,0);
    _ALU("SBC",SBC,0x0005,0x0003,1,0x0001,0);_ALU("SBC",SBC,0x0000,0x0000,1,0xFFFF,1);
    _ALU("ADinC",ADINC,0x1000,0x0234,0,0x1234,0);_ALU("ADinC",ADINC,0x1000,0x0234,1,0x0234,0);
    _ALU("MOV AZ",LAZ,0x1000,0x0234,1,0x0234,1);
    _Multiply(3,5,0,15);_Multiply(0xFFFF,5,0xFFFF,0xFFFB);                          // -1 x 5
    _Multiply(0x07FF,0x7FFF,0x03FF,0x7801);                                         // 2047 x 32767 = 03FF7801
    _Multiply(0xF800,0x8000,0x0400,0x0000);                                         // -2048 x -32768, its top bits not used

    LOAD(I(LMX,1),I(LMY,2),I(LMX,3),I(LMY,4),I(MZ0_,5));                            // Two products added
    fdspData[1] = 100;fdspData[2] = 200;fdspData[3] = 7;fdspData[4] = 0xFFFE;
    FDSPExecute(5);_Is("Sum of products",fdspData[5],19986);

    LOAD(I(JUMP,1),I(LAX,2),I(LAX,3),I(NOP,0),I(SAX,4));                            // The one after a jump is run,
    fdspData[1] = 4;fdspData[2] = 22;fdspData[3] = 33;                              // and the next isn't.
    FDSPExecute(3);_Is("Jump",fdspData[4],22);
    LOAD(I(NOP,0),I(SPC,1));FDSPExecute(2);_Is("MOV (nn),PC",fdspData[1],2);

    LOAD(I(LAX,1),I(OFFSET,7),I(LAX,2),I(SAX,3));                                   // OFFSET [31]
    fdspData[1] = 100;fdspData[2] = 5;fdspData[100] = 77;
    FDSPExecute(4);_Is("OFFSET",fdspData[3],77);
    LOAD(I(LAX,1),I(OFFSET,7),I(LAX,2),I(SAX,3));
    fdspData[1] = 100;fdspData[100] = 77;
    _Is("OFFSET isn't parted",FDSPExecute(2),3);FDSPExecute(1);_Is("OFFSET",fdspData[3],77);

    _Clear();                                                                       // From the end to the start
    FDSPSetProgram(2046,I(LAX,1));FDSPSetProgram(2047,I(ADD,1));FDSPSetProgram(0,I(SAZ,2));FDSPSetProgram(1,I(SPC,3));
    fdspData[1] = 21;FDSPJump(2046);FDSPExecute(4);
    _Is("Wrap",fdspData[2],42);_Is("Wrap's PC",fdspData[3],2);
    _Clear();                                                                       // A jump in the last word : 0 is after it
    FDSPSetProgram(2047,I(JUMP,1));FDSPSetProgram(0,I(LAX,2));FDSPSetProgram(1,I(LAX,3));FDSPSetProgram(500,I(SAX,4));
    fdspData[1] = 500;fdspData[2] = 9;fdspData[3] = 8;FDSPJump(2047);FDSPExecute(3);
    _Is("Jump at the end",fdspData[4],9);

    LOAD(I(DMA1,1),I(SDMD,9),I(DMA0,2),I(SDMD,3),I(LDMD,4),I(DMA0,5));              // DMA : read, then write
    fdspData[1] = 5;fdspData[2] = 0x1235;fdspData[4] = 0xBEEF;fdspData[5] = 0x2000;
    MEMWrite(0x51234,0x34);MEMWrite(0x51235,0x12);
    FDSPExecute(6);
    _Is("DMA read",fdspData[3],0x1234);_Is("DMA write",MEMRead(0x52000) | (MEMRead(0x52001) << 8),0xBEEF);
    LOAD(I(DMA1,1),I(LDMD,4),I(DMA0,2));FDSPExecute(3);_Is("DMA to ROM",MEMRead(0),0xFF);

    LOAD(I(INTRUDE,0),I(NOP,0),I(INTRUDE,0),I(NOP,0));                              // In, then out
    fdsp.intrudeAddress = 50;fdsp.intrudeData = 0xCAFE;fdsp.intrudeWrite = true;fdsp.intrudeStep = true;fdspData[51] = 0x1111;
    FDSPExecute(4);
    _Is("INTRUDE in",fdspData[50],0xCAFE);_Is("INTRUDE's address",fdsp.intrudeAddress,51);_Is("INTRUDE out",fdsp.intrudeData,0x1111);

    LOAD(I(DAC0,1),I(NOP,0),I(DAC0,2),I(NOPR,0),I(DAC0,1),I(NOPA,0),I(NOP,0));
    fdspData[1] = 1000;fdspData[2] = -1000;FDSPExecute(7);
    _Is("DAC values",fdsp.outputs,2);
    _Is("DAC left",fdspOutput[0].value == 1000 && fdspOutput[0].side == FDSP_LEFT && fdspOutput[0].time == 0,1);
    _Is("DAC right",fdspOutput[1].value == -1000 && fdspOutput[1].side == FDSP_RIGHT && fdspOutput[1].time == 2,1);
}

// *******************************************************************************************
//
//                                          The model
//
// *******************************************************************************************

static struct { long ax,az,mx,mz;int c,pc,npc,last,offset;uint16_t ram[2048],rom[2048]; } m;

static long _Signed(long v,int bits) { v &= (1L << bits) - 1;return (v >> (bits - 1)) ? v - (1L << bits) : v; }

static void _ModelStep(void) {
    const int op = m.rom[m.pc] >> 11;
    int a = m.rom[m.pc] & 2047;
    if (m.offset >= 0) { a = m.offset;m.offset = -1; }
    const int following = m.npc;
    m.pc = m.npc;m.npc = (m.npc + 1) % 2048;
    long v = m.ram[a];
    switch (op) {
        case MZ0_:  m.ram[a] = m.mz & 0xFFFF;break;
        case MZ1_:  m.ram[a] = _Signed(m.mz >> 16,12);m.mz = 0;break;
        case LMX:   m.mx = _Signed(v,12);break;
        case LMY:   m.mz = _Signed(m.mz + m.mx * _Signed(v,16),28);break;
        case CMPR:  m.ram[a] = 0;break;
        case OFFSET: m.offset = m.ram[m.last] % 2048;break;
        case SPC:   m.ram[a] = following;break;
        case LAX:   m.ax = v;break;
        case SAX:   m.ram[a] = m.ax;break;
        case SAZ:   m.ram[a] = m.az;break;
        case ADD:   m.az = m.ax + v;m.c = m.az > 65535;break;
        case SUB:   m.az = m.ax - v;m.c = m.az < 0;break;
        case AND:   m.az = m.ax & v;break;
        case OR:    m.az = m.ax | v;break;
        case ADC:   m.az = m.ax + v + m.c;m.c = m.az > 65535;break;
        case SBC:   m.az = m.ax - v - m.c;m.c = m.az < 0;break;
        case ADINC: if (m.c) { m.az = v;m.c = 0; } else { m.az = m.ax + v;m.c = m.az > 65535; } break;
        case LAZ:   m.az = v;break;
        case JUMP:  m.npc = v % 2048;break;
    }
    m.az &= 0xFFFF;m.last = a;
}

static void _Random(int seed) {
    static const uint8_t ops[] = { MZ0_,MZ1_,LMX,LMY,CMPR,NOP,OFFSET,SPC,LAX,SAX,SAZ,ADD,SUB,AND,OR,ADC,SBC,ADINC,LAZ,DAC1,DAC2,DAC12,NOPA,JUMP };
    srand(seed);
    _Clear();memset(&m,0,sizeof(m));m.npc = 1;m.offset = -1;
    int before = 0;
    for (int i = 0;i < 2048;i++) {
        int op = ops[rand() % sizeof(ops)];
        if (before == OFFSET && op == OFFSET) op = NOP;                             // (Two together mean nothing.)
        if (i == 2047 && op == OFFSET) op = NOP;
        before = op;
        m.rom[i] = I(op,rand() & 2047);FDSPSetProgram(i,m.rom[i]);
        m.ram[i] = fdspData[i] = rand() >> 4;
    }
    int left = 20000;
    while (left > 0) {
        const int n = FDSPExecute(1 + rand() % 40);
        for (int i = 0;i < n;i++) _ModelStep();
        left -= n;
        if (fdsp.pc != m.pc || (uint16_t)fdsp.az != m.az || fdsp.carry != m.c) { _Is("Random : PC",fdsp.pc,m.pc);_Is("Random : AZ",(uint16_t)fdsp.az,m.az);_Is("Random : carry",fdsp.carry,m.c);return; }
    }
    _Is("Random",memcmp(m.ram,fdspData,sizeof(m.ram)),0);
}

int main(void) {
    if (!MEMInitialise(&ports) || !FDSPInitialise()) return 1;
    _Worked();
    for (int i = 0;i < 1000 && wrong < 20;i++) _Random(i);
    printf("%d tests, %d wrong\n",tests,wrong);
    return wrong != 0;
}
