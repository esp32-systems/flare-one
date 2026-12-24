// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      blittest.c
//      Purpose :   Tests of the blitter.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      First commands with answers worked out by hand from the guide. Then a lot of random ones, done by the quick
//      routines and by the general one, in one go and in pieces, which should all be the same.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flare_memory.h"
#include "flareblit_module.h"

extern FLAREBLITTER slowBlt;
void SlowReset(void);
void SlowSetProgram(int byte,uint8_t data);
void SlowCommand(uint8_t command);
int SlowExecute(int clocks);

#define PROGRAM     (0x50000)
#define RAM         (0x40000)
enum { RUN = 1,COLST = 2,PARRD = 4,SRCUP = 8,DSTUP = 16,TYPE0 = 0,TYPE1 = 32,TYPE2 = 64,TYPE3 = 96,LINDR = 128 };
enum { STEP8 = 1,ILCNT8 = 2,CMPBIT = 4,HIRES = 8,LKUP = 16,YFRAC = 32,DSIGN = 64,SSIGN = 128 };
enum { CMPLT = 1,CMPEQ = 2,CMPGT = 4,CMPBEQ = 8,NEITHER = 16,DESTINATION = 32,SOURCE = 64,BOTH = 128,PAINT = SOURCE | BOTH };

static uint8_t In(uint8_t port) { return 0xFF; }
static void Out(uint8_t port,uint8_t data) { }
static const FLAREPORTS ports = { In,Out };

static int tests = 0,wrong = 0;
static void Check(const char *name,uint32_t is,uint32_t should) {
    tests++;
    if (is != should) { wrong++;printf("%s : is %X, should be %X\n",name,is,should); }
}

static void Fill(uint32_t a,int size,uint8_t d) { while (size-- > 0) MEMWrite(a++,d); }

/**
 * @brief      The memory there should be these, in hex. A dot is 0, for pictures.
 */
static void Memory(const char *name,uint32_t a,const char *bytes) {
    char title[64];
    for (int i = 0;*bytes != '\0';i++) {
        unsigned n;
        while (*bytes == ' ') bytes++;
        if (sscanf(bytes,"%2x",&n) != 1) break;
        bytes += 2;
        snprintf(title,sizeof(title),"%s, byte %d",name,i);
        Check(title,MEMRead(a + i),n);
    }
}

static uint32_t at;
static void Put(uint8_t d) { MEMWrite(at++,d); }
static void Command(uint32_t source,uint32_t destination,int mode,int logic,int outer,int inner,int step,int pattern) {
    Put(source);Put(source >> 8);Put(source >> 16);Put(destination);Put(destination >> 8);Put(destination >> 16);
    Put(mode);Put(logic);Put(outer);Put(inner);Put(step);Put(pattern);
}
#define HALF    (0x800000)                                                          // In an address : the other half of the byte

static int Go(uint8_t command) {
    BLTSetProgram(0,PROGRAM & 0xFF);BLTSetProgram(1,(PROGRAM >> 8) & 0xFF);BLTSetProgram(2,PROGRAM >> 16);
    BLTCommand(command);
    int clocks = 0;
    while (blt.running) clocks += BLTExecute(757);
    return clocks;
}

static void ByHand(void) {
    //  A fill of 10 bytes. 12 bytes of command, 10 writes, and the next command : 23 cycles of 4 clocks.
    Fill(RAM,0x10000,0);at = PROGRAM;
    Command(0,RAM + 0x101,0,PAINT,1,10,0,0x5A);Put(0);
    Check("Fill's clocks",Go(RUN | TYPE2),92);
    Memory("Fill",RAM + 0x100,"00 5A 5A 5A 5A 5A 5A 5A 5A 5A 5A 00");
    Check("Address afterwards",blt.destination >> 1,RAM + 0x10B);

    //  A copy : a read and a write for each. Then downwards, from the top, onto itself.
    at = PROGRAM;for (int i = 0;i < 6;i++) MEMWrite(RAM + 0x200 + i,i + 1);
    Command(RAM + 0x200,RAM + 0x210,0,PAINT,1,6,0,0);Put(0);
    Check("Copy's clocks",Go(RUN | TYPE1),(12 + 12 + 1) * 4);
    Memory("Copy",RAM + 0x20F,"00 01 02 03 04 05 06 00");
    at = PROGRAM;Command(RAM + 0x215,RAM + 0x217,DSIGN | SSIGN,PAINT,1,6,0,0);Put(0);Go(RUN | TYPE1);
    Memory("Copy down",RAM + 0x20F,"00 01 02 01 02 03 04 05 06 00");

    //  A rectangle, 3 by 2, on the screen : 253 from its right to its left on the next line. Then nothing at (3,0).
    at = PROGRAM;Command(0,RAM + 0x305,0,PAINT,2,3,253,0x11);Put(0);Go(RUN | TYPE2 | DSTUP);
    Memory("Rectangle",RAM + 0x304,"00 11 11 11 00");Memory("Rectangle",RAM + 0x404,"00 11 11 11 00");Memory("Rectangle",RAM + 0x504,"00 00");

    //  The guide's R, page 55, 6 across. The least significant bits aren't used, so bit 2 is the left.
    static const uint8_t letter[] = { 0x78,0x88,0x88,0x48,0x38,0x28,0x48,0x88,0x88,0x00 };
    static const char *picture[] = { ".xxxx.",".x...x",".x...x",".x..x.",".xxx..",".x.x..",".x..x.",".x...x",".x...x","......" };
    for (int i = 0;i < 10;i++) MEMWrite(RAM + 0x1000 + i,letter[i]);
    //  The font is in the source's register, so it paints with the destination's, which has the pattern.
    at = PROGRAM;Command(RAM + 0x1000,RAM + 0x1110,CMPBIT,DESTINATION | BOTH,10,6,250,0x33);Put(0);
    Go(RUN | TYPE3 | DSTUP);
    for (int y = 0;y < 10;y++) for (int x = 0;x < 6;x++) Check("Character",MEMRead(RAM + 0x1110 + y * 256 + x),(picture[y][x] == 'x') ? 0x33 : 0);

    //  Hi-res : 3 half bytes of 7, from the right half of the first. The left is bits 0 to 3. The destination has to be
    //  read, so what is painted comes from memory too.
    Fill(RAM + 0x2000,4,0xAB);Fill(RAM + 0x2100,2,0x77);at = PROGRAM;
    Command(RAM + 0x2100,(RAM + 0x2000) | HALF,HIRES,PAINT,1,3,0,0);Put(0);Go(RUN | TYPE0);
    Memory("Hi-res",RAM + 0x2000,"7B 77 AB AB");

    //  A hi-res copy from a right half to a left one : they are swapped.
    MEMWrite(RAM + 0x2200,0x21);MEMWrite(RAM + 0x2201,0x43);MEMWrite(RAM + 0x2202,0x65);Fill(RAM + 0x2210,3,0);
    at = PROGRAM;Command((RAM + 0x2200) | HALF,RAM + 0x2210,HIRES,PAINT,1,4,0,0);Put(0);Go(RUN | TYPE0);
    Memory("Hi-res copy",RAM + 0x2210,"32 54 00");

    //  The logic : source 1100, destination 1010, for all 16. Bit 3 of the answer is both, 2 the source only ...
    for (int l = 0;l < 16;l++) {
        MEMWrite(RAM + 0x2300,0xCC);MEMWrite(RAM + 0x2301,0xAA);
        at = PROGRAM;Command(RAM + 0x2300,RAM + 0x2301,0,l << 4,1,1,0,0);Put(0);Go(RUN | TYPE0);
        Check("Logic",MEMRead(RAM + 0x2301),l * 0x11);
    }

    //  Transparent : those the same as the pattern aren't copied.
    static const uint8_t sprite[] = { 9,0,9,0 };
    for (int i = 0;i < 4;i++) { MEMWrite(RAM + 0x2400 + i,sprite[i]);MEMWrite(RAM + 0x2410 + i,0x40 + i); }
    at = PROGRAM;Command(RAM + 0x2400,RAM + 0x2410,0,PAINT | CMPBEQ,1,4,0,0);Put(0);
    Check("Transparent's clocks",Go(RUN | TYPE1),12 * 4 + 4 * 4 + 2 * 4 + 2 * 2 + 4);
    Memory("Transparent",RAM + 0x2410,"09 41 09 43");

    //  Planes : bits 6 and 7. Not written where the destination's is greater (guide, page 62).
    static const uint8_t planes[] = { 0x00,0x40,0x80,0xC0 };
    for (int i = 0;i < 4;i++) { MEMWrite(RAM + 0x2500 + i,0x81);MEMWrite(RAM + 0x2510 + i,planes[i]); }
    at = PROGRAM;Command(RAM + 0x2500,RAM + 0x2510,0,PAINT | CMPGT,1,4,0,0);Put(0);Go(RUN | TYPE0);
    Memory("Planes, greater",RAM + 0x2510,"81 81 81 C0");
    for (int i = 0;i < 4;i++) MEMWrite(RAM + 0x2510 + i,planes[i]);
    at = PROGRAM;Command(RAM + 0x2500,RAM + 0x2510,0,PAINT | CMPLT | CMPEQ,1,4,0,0);Put(0);Go(RUN | TYPE0);
    Memory("Planes, less or equal",RAM + 0x2510,"00 40 80 81");

    //  Wrapping : only the low 64K of an address changes.
    MEMWrite(0x60000,0);MEMWrite(0x70000,0);
    at = PROGRAM;Command(0,0x6FFFE,0,PAINT,1,4,0,0x99);Put(0);Go(RUN | TYPE2);
    Memory("Wrapping",0x6FFFE,"99 99 00");Memory("Wrapping",0x60000,"99 99");

    //  Look-up : each byte is changed for the one it says in a table.
    for (int i = 0;i < 256;i++) MEMWrite(RAM + 0x2600 + i,i ^ 0xFF);
    MEMWrite(RAM + 0x2700,0x01);MEMWrite(RAM + 0x2701,0x80);
    at = PROGRAM;Command(RAM + 0x2600,RAM + 0x2700,LKUP,PAINT,1,2,0,0);Put(0);Go(RUN | TYPE0);
    Memory("Look-up",RAM + 0x2700,"FE 7F");

    //  A line, 10 across and 4 down. 5 is what is left at first, and 4 is taken for each : below 0, down one and 10 back.
    static const int down[] = { 0,0,1,1,2,2,2,3,3,4 };
    Fill(RAM + 0x3000,0x600,0);at = PROGRAM;
    Command((10 << 8) | 5,RAM + 0x3010,YFRAC,PAINT,1,10,4,0x22);Put(0);Go(RUN | TYPE2 | LINDR);
    for (int y = 0;y < 6;y++) for (int x = 0;x < 12;x++) Check("Line",MEMRead(RAM + 0x3010 + y * 256 + x),(x < 10 && down[x] == y) ? 0x22 : 0);
    //  The same, going up and left, and steep.
    Fill(RAM + 0x3000,0xD00,0);at = PROGRAM;
    Command((10 << 8) | 5,RAM + 0x3C10,DSIGN | SSIGN,PAINT,1,10,4,0x22);Put(0);Go(RUN | TYPE2 | LINDR);
    for (int y = 0;y < 10;y++) for (int x = 0;x < 6;x++) Check("Steep line",MEMRead(RAM + 0x3C10 - y * 256 - x),(down[y] == x) ? 0x22 : 0);

    //  Parameters each time round : 2 of 5s, 3 of 6s. And then another command, a fill.
    Fill(RAM + 0x2800,16,0);at = PROGRAM;
    Command(0,RAM + 0x2800,0,PAINT,2,2,1,0x55);Put(3);Put(0);Put(0x66);
    Put(RUN | TYPE2);Command(0,RAM + 0x2808,0,PAINT,1,2,0,0x77);Put(0);
    Go(RUN | TYPE2 | PARRD | DSTUP);
    Memory("Parameters",RAM + 0x2800,"55 55 00 66 66 66 00 00 77 77 00");

    //  A search for 77, stopping at it. Then on to the next.
    Fill(RAM + 0x2900,16,0);MEMWrite(RAM + 0x2903,0x77);MEMWrite(RAM + 0x2907,0x77);at = PROGRAM;
    Command(RAM + 0x2900,RAM + 0x2900,0,CMPBEQ | PAINT,1,10,0,0x77);Put(0);
    Go(RUN | TYPE1 | COLST);
    Check("Found it",blt.destination >> 1,RAM + 0x2903);
    BLTCommand(RUN | TYPE1 | COLST);while (blt.running) BLTExecute(100);
    Check("Found the next",blt.destination >> 1,RAM + 0x2907);
    BLTCommand(RUN | TYPE1 | COLST);while (blt.running) BLTExecute(100);
    Check("No more",blt.destination >> 1,RAM + 0x290A);

    //  The inner count has 9 bits : 0 and the ninth is 256. All of them 0 is 512.
    Fill(RAM + 0x2A00,0x300,0);at = PROGRAM;Command(0,RAM + 0x2A00,ILCNT8,PAINT,1,0,0,1);Put(0);Go(RUN | TYPE2);
    Check("256",MEMRead(RAM + 0x2AFF) == 1 && MEMRead(RAM + 0x2B00) == 0,1);
    at = PROGRAM;Command(0,RAM + 0x2A00,0,PAINT,1,0,0,2);Put(0);Go(RUN | TYPE2);
    Check("512",MEMRead(RAM + 0x2BFF) == 2 && MEMRead(RAM + 0x2C00) == 0,1);
}

static uint32_t seed = 12345;
static uint32_t Random(uint32_t n) { seed = seed * 1103515245 + 12345;return (seed >> 8) % n; }
static uint32_t Sum(void) {
    uint32_t n = 0;
    for (int p = 16;p < 28;p++) for (int i = 0;i < FLARE_PAGE_SIZE;i++) n = n * 31 + flareMemory.read[p][i];
    return n;
}
static uint8_t before[12 * FLARE_PAGE_SIZE];
static void Keep(bool back) {
    for (int p = 0;p < 12;p++) if (back) memcpy(flareMemory.write[p + 16],before + p * FLARE_PAGE_SIZE,FLARE_PAGE_SIZE);
                               else memcpy(before + p * FLARE_PAGE_SIZE,flareMemory.read[p + 16],FLARE_PAGE_SIZE);
}

static void AtRandom(void) {
    for (uint32_t i = 0;i < 0x30000;i++) MEMWrite(RAM + i,Random(256));
    for (int n = 0;n < 3000;n++) {
        at = PROGRAM;
        uint8_t first = 0;
        const int commands = 1 + Random(3);
        for (int c = 0;c < commands;c++) {
            const bool plain = Random(2);                                           // Half of them the quick ones
            const uint8_t command = RUN | (Random(256) & (plain ? (SRCUP | DSTUP) : (SRCUP | DSTUP | TYPE3 | LINDR))) | (plain ? (Random(2) ? TYPE1 : TYPE2) : 0);
            if (c == 0) first = command; else Put(command);
            Command(RAM + Random(0x10000) + (Random(2) ? HALF : 0),(Random(2) ? RAM : 0x60000) + (Random(4) ? Random(0x10000) : 0xFFF0) + (Random(2) ? HALF : 0),
                    plain ? Random(4) : Random(256),plain ? (Random(3) ? PAINT : Random(16) << 4) : Random(256),1 + Random(8),Random(256),Random(256),Random(256));
        }
        Put(0);
        Keep(false);
        BLTReset();BLTSetProgram(0,0);BLTSetProgram(1,0);BLTSetProgram(2,PROGRAM >> 16);BLTCommand(first);
        const bool pieces = Random(2);
        int clocks = 0,slow = 0;
        while (blt.running) clocks += BLTExecute(pieces ? 1 + Random(100) : 1000000);
        const uint32_t sum = Sum();
        Keep(true);
        SlowReset();SlowSetProgram(0,0);SlowSetProgram(1,0);SlowSetProgram(2,PROGRAM >> 16);SlowCommand(first);
        while (slowBlt.running) slow += SlowExecute(1000000);
        Check("Random : clocks",clocks,slow);
        Check("Random : destination",blt.destination,slowBlt.destination);
        Check("Random : source",blt.source,slowBlt.source);
        Check("Random : writes",blt.writes,slowBlt.writes);
        Check("Random : memory",sum,Sum());
        if (wrong > 20) return;
    }
}

int main(void) {
    if (!MEMInitialise(&ports)) return 1;
    BLTReset();
    ByHand();
    AtRandom();
    printf("Blitter : %d tests, %d wrong\n",tests,wrong);
    return wrong != 0;
}
