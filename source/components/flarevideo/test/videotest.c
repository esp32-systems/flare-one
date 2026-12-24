// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      videotest.c
//      Purpose :   Tests of the video chip.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include <string.h>
#include "flare_memory.h"
#include "flarevideo_module.h"

static uint8_t In(uint8_t port) { return 0xFF; }
static void Out(uint8_t port,uint8_t data) { }
static const FLAREPORTS ports = { In,Out };
#define SCREEN      (0x20000)                                                       // The first of the two

static int tests = 0,wrong = 0;
static void Check(const char *name,uint32_t is,uint32_t should) {
    tests++;
    if (is != should) { wrong++;printf("%s : is %X, should be %X\n",name,is,should); }
}

static uint32_t drawn[768];
static void Draw(int line) {
    static FVIDLINE l;
    FVIDStartLine(FVID_TOP + line);
    FVIDCopyLine(line,&l);FVIDDrawLine(&l,drawn);
}

/**
 * @brief      A hi-res pixel, 0 to 511, as red, green, blue. It is two on the display, the same.
 */
static uint32_t Pixel(int x) {
    const uint8_t *p = (const uint8_t *)drawn + x * 6;                              // Blue is first
    if (memcmp(p,p + 3,3) != 0) return 0xDEAD0000;
    return (p[2] << 16) | (p[1] << 8) | p[0];
}
static void Set(int reg,int data) { FVIDWrite(reg,data); }
static void Bytes(int a,int b,int c,int d) { const int n[] = { a,b,c,d };for (int i = 0;i < 4;i++) MEMWrite(SCREEN + i,n[i]); }

int main(void) {
    if (!MEMInitialise(&ports)) return 1;
    FVIDReset();

    //  Lo-res, 8 bits : RRRGGGBB [19]
    Bytes(0xE0,0x1C,0x03,0x92);Draw(0);
    Check("Red",Pixel(0),0xFF0000);Check("Red, its right",Pixel(1),0xFF0000);
    Check("Green",Pixel(2),0x00FF00);Check("Blue",Pixel(4),0x0000FF);
    Check("Levels",Pixel(6),((4 * 255 / 7) << 16) | ((4 * 255 / 7) << 8) | (2 * 255 / 3));

    //  Hi-res, 4 bits, the low half first : brightness, red, green, blue. 5 and 6 are any colours that are wanted.
    Set(0x09,0x01);Bytes(0x4F,0x2C,0x19,0x65);Draw(0);
    Check("Bright white",Pixel(0),0xFFFFFF);Check("Red, not bright",Pixel(1),(5 * 255 / 7) << 16);
    Check("Bright red's red",Pixel(2) >> 16,0xFF);Check("Green, not bright",Pixel(3),(5 * 255 / 7) << 8);
    Set(0x0E,0xE0);Set(0x0F,0x03);Draw(0);
    Check("Colour 5",Pixel(6),0xFF0000);Check("Colour 6",Pixel(7),0x0000FF);

    //  3 bits : the top one isn't used
    Set(0x09,0x21);Bytes(0xF7,0x8C,0,0);Draw(0);
    Check("3 bit white",Pixel(0),0xFFFFFF);Check("3 bit white, top bit",Pixel(1),0xFFFFFF);
    Check("3 bit red",Pixel(2),0xFF0000);Check("3 bit black",Pixel(3),0);

    //  Mixed : a byte with its top bit is two hi-res pixels
    Set(0x09,0x80);Bytes(0x60,0x8F,0x1C,0);Draw(0);
    Check("Mixed lo-res",Pixel(0),(3 * 255 / 7) << 16);Check("Mixed lo-res, right",Pixel(1),(3 * 255 / 7) << 16);
    Check("Mixed hi-res",Pixel(2),0xFFFFFF);Check("Mixed after",Pixel(4),0x00FF00);

    //  Colour hold : the transparent one is the last colour, or the border at the left
    Set(0x09,0x08);Set(0x0A,0x03);Set(0x0D,0x55);Bytes(0x55,0xE0,0x55,0x55);Draw(0);
    Check("Hold, the border",Pixel(0),0x0000FF);Check("Hold, red",Pixel(2),0xFF0000);Check("Hold, on",Pixel(6),0xFF0000);

    //  Scrolling : sideways goes round in the line, and down in the 64K. The other screen.
    Set(0x09,0);Bytes(0xE0,0,0,0);MEMWrite(SCREEN + 0xFF05,0x1C);MEMWrite(SCREEN + 0x10005,0x03);
    Set(0x0B,0xFE);Set(0x0C,0);Draw(0);Check("Scrolled",Pixel(4),0xFF0000);
    Set(0x0B,0);Set(0x0C,0xFF);Draw(0);Check("Scrolled down",Pixel(10),0x00FF00);
    Draw(1);Check("And round",Pixel(0),0xFF0000);
    Set(0x0C,0);Set(0x08,0x40);Draw(0);Check("The other screen",Pixel(10),0x0000FF);

    //  Its line of 9 bits interrupts, and no other. It stays until it is acknowledged.
    Set(0x08,0x04);Set(0x07,0x23);
    int count = 0,last = 0;
    for (int i = 0;i < 312;i++) if (FVIDStartLine(i)) { count++;last = i; }
    Check("Interrupts",count,1);Check("On line",last,0x123);Check("Held",fvid.pending,1);

    //  The beam [24] : the low 8 of each, and the rest in port 6
    Set(0x06,0x08);
    Check("Beam x",FVIDBeam(4,0x2A5,0x123),0xA5);Check("Beam y",FVIDBeam(5,0x2A5,0x123),0x23);
    Check("The rest",FVIDBeam(6,0x2A5,0x123) & 7,4 | 2);Check("The interrupt",FVIDBeam(6,0,0) & 0x10,0x10);

    //  The palette board
    FVIDPaletteWrite(0,0xE0);FVIDPaletteWrite(1,0);FVIDPaletteWrite(1,63);FVIDPaletteWrite(1,32);
    Set(0x08,0);Draw(0);Check("A palette colour",Pixel(0),0x00FF82);
    FVIDPaletteWrite(3,0xE0);FVIDPaletteRead(1);Check("Read back",FVIDPaletteRead(1),63);

    //  Genlock : where a pixel's top bit is 0, the picture from outside
    static uint32_t outside[256 * 256];
    for (int i = 0;i < 256 * 256;i++) outside[i] = 0x123456;
    fvidOutside = outside;Set(0x09,0x02);Bytes(0x1C,0xFF,0,0);Draw(0);
    Check("Outside",Pixel(0),0x123456);Check("Inside",Pixel(2),0xFFFFFF);

    printf("Video : %d tests, %d wrong\n",tests,wrong);
    return wrong != 0;
}
