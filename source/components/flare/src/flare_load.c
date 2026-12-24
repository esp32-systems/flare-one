// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_load.c
//      Purpose :   Loading .FL1 programs.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      An .FL1 file is what a program was sent to the Flare One as, from the PC it was written on. It is parts, each with
//      a byte to say what it is, and then words, low byte first :
//
//          F1                                      It is for a Flare One (added for the Slipstream emulator)
//          C8 segment offset unknown size data     Load this, at segment * 16 + offset
//          CA segment offset                       Start at that offset
//
//      The program expects the machine as the loader in it left things : see FLAREStart().
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "flare_machine.h"

#define MAX_SIZE        (0x100000 + 4096)
#define RAM             (0x40000)

static inline int _Word(const uint8_t *p) { return p[0] | (p[1] << 8); }

/**
 * @brief      Make the machine ready for a program, as the loader did. Then it can be put in memory.
 */
void FLAREStart(uint16_t start) {
    static const uint8_t handler[] = { 0xF3,0xF5,0xDB,0x07,0xF1,0xFB,0xED,0x4D };   // At 38 : DI, PUSH AF, IN A,(7), POP AF, EI, RETI
    static const uint8_t swapping[] = { 0xFF };                                     // The Transformers demo reads address 1.
    FLAREReset();
    MEMLoad(RAM + 0x38,handler,sizeof(handler));
    MEMLoad(RAM + 1,swapping,sizeof(swapping));
    for (int i = 0;i < 4;i++) MEMSetBank(i,(RAM >> 14) + i);
    z80.im = 1;z80.sp.w = 0x3FC;z80.pc = start;
}

/**
 * @brief      Load a program, and start it.
 *
 * @return     false if it isn't one. Nothing is changed.
 */
bool FLARELoad(const uint8_t *data,int size) {
    int start = -1;
    for (int pass = 0;pass < 2;pass++) {                                            // Look through it, and then do it.
        for (int p = 0;p < size;) {
            const int type = data[p++];
            if (type == 0xF1) continue;
            if (type == 0xC8 && p + 8 <= size && p + 8 + _Word(data + p + 6) <= size) {
                const int length = _Word(data + p + 6);
                const uint32_t to = (_Word(data + p) * 16 + _Word(data + p + 2)) & 0xFFFFF;
                p += 8;
                if (pass == 1) MEMLoad(to,data + p,length);
                p += length;
            } else if (type == 0xCA && p + 4 <= size) {
                start = _Word(data + p + 2);p += 4;
            } else return false;
        }
        if (start < 0) return false;
        if (pass == 0) FLAREStart(start);
    }
    return true;
}

bool FLARELoadFile(const char *name) {
    char file[FS_MAXFILENAMESIZE+1];
    if (strlen(name) > FS_MAXFILENAMESIZE) return false;
    strcpy(file,name);
    int32_t h = FSOpenMode(file,FSMODE_READ);
    if (h < 0) return false;
    const int32_t size = FSSize(h);
    uint8_t *data = (size > 0 && size <= MAX_SIZE) ? malloc(size) : NULL;
    const bool ok = data != NULL && FSRead(h,data,size) == size;
    FSClose(h);
    const bool loaded = ok && FLARELoad(data,size);
    free(data);
    return loaded;
}
