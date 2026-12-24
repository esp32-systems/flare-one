// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      zex.c
//      Purpose :   Runs ZEXDOC or ZEXALL (CP/M programs) in the Flare One's memory.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      zex <file.com>
//
//      Port F0 is CP/M's calls 2 and 9, and F1 the end.
//

#include <stdio.h>
#include <string.h>
#include "flare_memory.h"

static bool finished = false;

static uint8_t _Read(uint8_t port) { return 0xFF; }
static void _Write(uint8_t port,uint8_t d) {
    if (port == 0xF1) { finished = true;z80.stop = true; }
    if (port != 0xF0) return;
    if (d == 2) putchar(z80.de.b.l);
    if (d == 9) for (uint16_t a = z80.de.w;;a++) {
        const uint8_t c = MEMRead(FLARE_RAM_PAGE * FLARE_PAGE_SIZE + a);
        if (c == '$') break;
        putchar(c);
    }
    fflush(stdout);
}
static const FLAREPORTS ports = { _Read,_Write };

int main(int argc,char *argv[]) {
    static uint8_t com[0xF000];
    static const uint8_t low[] = { 0xD3,0xF1,0x18,0xFE,0x00,0xC3,0x00,0xF0 };       // OUT ($F1),A : JR * : ... JP $F000
    static const uint8_t bdos[] = { 0x79,0xD3,0xF0,0xC9 };                          // LD A,C : OUT ($F0),A : RET
    FILE *f = (argc > 1) ? fopen(argv[1],"rb") : NULL;
    if (f == NULL || !MEMInitialise(&ports)) { printf("zex <file.com>\n");return 1; }
    const int size = fread(com,1,sizeof(com),f);
    fclose(f);
    const uint32_t ram = FLARE_RAM_PAGE * FLARE_PAGE_SIZE;
    MEMLoad(ram,low,sizeof(low));MEMLoad(ram + 0xF000,bdos,sizeof(bdos));MEMLoad(ram + 0x100,com,size);
    for (int i = 0;i < 4;i++) MEMSetBank(i,FLARE_RAM_PAGE + i);
    Z80Reset();z80.pc = 0x100;z80.sp.w = 0xF000;z80.waits = true;
    while (!finished) Z80Execute(378);                                              // As a line would
    printf("\n");
    return 0;
}
