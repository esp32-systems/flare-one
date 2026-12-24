// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flarevideo.c
//      Purpose :   The Flare One's video chip.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The machine copies each line as it is shown, with the registers it has, and it is drawn from
//      the copy. A byte of the screen becomes a colour of 8 bits, RRRGGGBB, or two in hi-res. Then
//      colour hold, then the palette.
//
//      Page numbers are of the guide.
//

#include <string.h>
#include "common_module.h"
#include "flare_memory.h"
#include "flarevideo_module.h"

enum { V_HIRES = 0x01,V_INCRUST = 0x02,V_BORDER = 0x04,V_HOLD = 0x08,V_MASK7 = 0x20,V_MASK6 = 0x40,V_VARIABLE = 0x80 };
#define SCREEN2         (0x40)                                                      // Command 1
#define PEN_OPEN        (0x08)                                                      // Baud rate : the pen's registers are the beam

FLAREVIDEO fvid;
uint32_t fvidPalette[256];
uint32_t fvidPaletteChanges = 0;
const uint32_t *fvidOutside = NULL;

static uint8_t dac[256][3];                                                         // The palette board's : 6 bits each
static uint8_t dacWrite,dacRead,dacMask;
static int dacCount;

static uint32_t _Physical(int c) {                                                  // 3 bits of red and green, and 2 of blue
    const uint32_t r = (c >> 5) * 255 / 7,g = ((c >> 2) & 7) * 255 / 7,b = (c & 3) * 255 / 3;
    return (r << 16) | (g << 8) | b;
}

void FVIDReset(void) {
    memset(&fvid,0,sizeof(fvid));
    fvid.magenta = 0xE3;fvid.yellow = 0xFC;                                         // Those colours, until it is told otherwise
    for (int i = 0;i < 256;i++) {
        fvidPalette[i] = _Physical(i);
        for (int c = 0;c < 3;c++) dac[i][c] = (fvidPalette[i] >> (18 - c * 8)) & 63;
    }
    dacWrite = dacRead = 0;dacMask = 0xFF;dacCount = 0;
    fvidPaletteChanges++;
}

void FVIDWrite(uint8_t port,uint8_t data) {
    switch (port) {
        case 0x06:  fvid.baud = data;break;
        case 0x07:  fvid.interrupt = data;break;
        case 0x08:  fvid.command1 = data;break;
        case 0x09:  fvid.command2 = data;break;
        case 0x0A:  fvid.border = data;break;
        case 0x0B:  fvid.scroll = (fvid.scroll & 0xFF00) | data;break;
        case 0x0C:  fvid.scroll = (fvid.scroll & 0x00FF) | (data << 8);break;
        case 0x0D:  fvid.transparent = data;break;
        case 0x0E:  fvid.magenta = data;break;
        case 0x0F:  fvid.yellow = data;break;
    }
}

bool KEEPINRAM(FVIDStartLine)(int line) {
    fvid.hires = (fvid.command2 & V_HIRES) != 0;
    if (line == 0) fvid.penSeen = false;                                            // At the start of each frame [24]
    if (line != (fvid.interrupt | ((fvid.command1 & 4) << 6))) return false;
    fvid.pending = true;
    return true;
}

/**
 * @brief      Where the beam is now, or where the light pen saw it [24].
 */
uint8_t FVIDBeam(int port,int x,int y) {
    const int nowY = y;
    if (!(fvid.baud & PEN_OPEN)) { x = fvid.penX;y = fvid.penY; }
    if (port == 0x04) return x;
    if (port == 0x05) return y;
    return ((nowY >> 1) & 0xE0) | (fvid.pending ? 0x10 : 0) | (fvid.penSeen ? 0x08 : 0) | ((y >> 6) & 4) | ((x >> 8) & 3);
}

/**
 * @brief      Copy a line. It is read from the screen in one go [7], so scrolling sideways goes round in the line.
 */
void KEEPINRAM(FVIDCopyLine)(int line,FVIDLINE *l) {
    l->line = line;l->hires = fvid.hires;
    l->command2 = fvid.command2;l->border = fvid.border;l->transparent = fvid.transparent;
    l->magenta = fvid.magenta;l->yellow = fvid.yellow;
    l->palette = fvidPaletteChanges;
    const uint16_t a = fvid.scroll + line * 256;
    const uint8_t *row = flareMemory.read[((fvid.command1 & SCREEN2) ? FLARE_SCREEN_PAGE + 4 : FLARE_SCREEN_PAGE) + (a >> 14)] + (a & 0x3F00);
    const int x = a & 0xFF;
    memcpy(l->data,row + x,256 - x);
    memcpy(l->data + 256 - x,row,x);
}

// *******************************************************************************************
//
//                                          Drawing
//
// *******************************************************************************************

static uint8_t low[256],high[16];                                                   // Bytes, and half bytes, to colours
static int tablesFor = -1;                                                          // The registers they were made with

/**
 * @brief      Make the tables of colours [19, 20].
 */
static void _MakeTables(const FVIDLINE *l) {
    static const uint8_t two[] = { 0,2,4,7 };                                       // Two bits of red or green
    static const uint8_t bright[] = { 0,2,5,7 };                                    // Hi-res : 1 is only brightness, 2 only colour
    for (int i = 0;i < 256;i++) {
        if (l->command2 & V_MASK6) low[i] = (two[(i >> 4) & 3] << 5) | (two[(i >> 2) & 3] << 2) | (i & 3);
        else if (l->command2 & V_MASK7) low[i] = (two[(i >> 5) & 3] << 5) | (i & 0x1F);
        else low[i] = i;
    }
    for (int i = 0;i < 16;i++) {
        const bool three = (l->command2 & V_MASK7) != 0;
        const int light = three ? 0 : i >> 3;
        #define LEVEL(bit) (((i >> bit) & 1) * 2 + (three ? (i >> bit) & 1 : light))
        const int r = LEVEL(2),g = LEVEL(1),b = LEVEL(0);
        high[i] = (bright[r] << 5) | (bright[g] << 2) | b;
        const int c = three ? i & 7 : i;
        if (c == 5) high[i] = l->magenta;
        if (c == 6) high[i] = l->yellow;
    }
}

static inline uint32_t *_Two(uint32_t *to,uint32_t a,uint32_t b) {                  // 2 pixels of one, and 2 of another
    to[0] = a | (a << 24);to[1] = (a >> 8) | (b << 16);to[2] = (b >> 16) | (b << 8);
    return to + 3;
}

/**
 * @brief      Draw a line where some of it may be the picture from outside [23].
 */
static void _DrawIncrusted(const FVIDLINE *l,const uint8_t *colour,const bool *local,uint32_t *to) {
    for (int x = 0;x < 512;x += 2) {
        const uint32_t out = (fvidOutside == NULL) ? 0 : fvidOutside[l->line * 256 + x / 2];
        to = _Two(to,local[x] ? fvidPalette[colour[x]] : out,local[x + 1] ? fvidPalette[colour[x + 1]] : out);
    }
}

void KEEPINRAM(FVIDDrawLine)(const FVIDLINE *l,uint32_t *to) {
    const int wanted = ((l->command2 & (V_MASK7 | V_MASK6)) << 16) | (l->magenta << 8) | l->yellow;
    if (wanted != tablesFor) { _MakeTables(l);tablesFor = wanted; }
    const bool variable = (l->command2 & V_VARIABLE) != 0;
    if (!variable && !l->hires && !(l->command2 & (V_HOLD | V_INCRUST))) {          // The usual one
        for (int x = 0;x < 256;x++) {
            const uint32_t c = fvidPalette[low[l->data[x]]];
            to = _Two(to,c,c);
        }
        return;
    }
    static uint8_t colour[512];
    static bool local[512];
    for (int x = 0;x < 256;x++) {
        const uint8_t d = l->data[x];
        if (variable ? (d & 0x80) != 0 : l->hires) {
            colour[x * 2] = high[d & 15];colour[x * 2 + 1] = high[d >> 4];          // The low half is the left [19].
            local[x * 2] = (d & 0x08) != 0;local[x * 2 + 1] = (d & 0x80) != 0;
        } else {
            colour[x * 2] = colour[x * 2 + 1] = low[d];
            local[x * 2] = local[x * 2 + 1] = (d & 0x80) != 0;
        }
    }
    if (l->command2 & V_HOLD) {                                                     // [20]
        uint8_t last = l->border;
        for (int x = 0;x < 512;x++) if (colour[x] == l->transparent) colour[x] = last; else last = colour[x];
    }
    if (l->command2 & V_INCRUST) { _DrawIncrusted(l,colour,local,to);return; }
    for (int x = 0;x < 512;x += 2) to = _Two(to,fvidPalette[colour[x]],fvidPalette[colour[x + 1]]);
}

// *******************************************************************************************
//
//                                      The palette board
//
// *******************************************************************************************

void FVIDPaletteWrite(int port,uint8_t data) {
    switch (port) {
        case 0: dacWrite = data;dacCount = 0;break;
        case 1: dac[dacWrite][dacCount++] = data & 63;                              // Red, green, blue
                if (dacCount == 3) {
                    uint32_t c = 0;
                    for (int i = 0;i < 3;i++) { const int n = dac[dacWrite][i];c = (c << 8) | (n << 2) | (n >> 4); }
                    dacCount = 0;
                    if (fvidPalette[dacWrite] != c) { fvidPalette[dacWrite] = c;fvidPaletteChanges++; }
                    dacWrite++;
                }
                break;
        case 2: dacMask = data;break;
        case 3: dacRead = data;dacCount = 0;break;
    }
}

uint8_t FVIDPaletteRead(int port) {
    if (port == 0) return dacWrite;
    if (port == 2) return dacMask;
    if (port == 3) return dacRead;
    const uint8_t d = dac[dacRead][dacCount++];
    if (dacCount == 3) { dacCount = 0;dacRead++; }
    return d;
}
