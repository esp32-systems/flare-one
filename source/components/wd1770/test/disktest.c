// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      disktest.c
//      Purpose :   Tests of the disk controller.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The storage here is one file, in memory.
//

#include <stdio.h>
#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "wd1770_module.h"

#define SIZE    (737280)
static uint8_t file[SIZE];
static int32_t at = 0,size = SIZE;
static bool isProtected = false;
static int writes = 0;

int32_t FSOpenMode(char *name,int mode) { at = 0;return strcmp(name,"a.dsk") == 0 ? 1 : -1; }
int32_t FSSize(int32_t h) { return size; }
int32_t FSSeek(int32_t h,uint32_t pos) { at = pos;return 0; }
int32_t FSRead(int32_t h,void *data,uint32_t n) { memcpy(data,file + at,n);at += n;return n; }
int32_t FSWrite(int32_t h,void *data,uint32_t n) { memcpy(file + at,data,n);at += n;writes++;return n; }
int32_t FSClose(int32_t h) { return 0; }
void STGLoading(void) {}
int32_t FSStatus(char *name,FSOBJECTINFO *info) { memset(info,0,sizeof(*info));info->isProtected = isProtected;return 0; }

static int tests = 0,wrong = 0;
static void Check(const char *name,int is,int should) {
    tests++;
    if (is != should) { wrong++;printf("%s : is %X, should be %X\n",name,is,should); }
}

static void Command(uint8_t c) { FDCWrite(0,c); }
static int Sum(int track,int side,int sector) { return (track * 7 + side * 101 + sector * 3) & 0xFF; }

/**
 * @brief      Read a sector as the ROM does : wait for DRQ, take a byte, until it isn't busy.
 */
static int Read(uint8_t *data) {
    int n = 0;
    while (FDCRead(0) & 1) { if (FDCRead(0) & 2) { data[n & 1023] = FDCRead(3);n++; } if (n > 9 * 512 + 1) break; }
    return n;
}

static void Seek(int track) { FDCWrite(3,track);Command(0x10); }

int main(void) {
    static uint8_t data[1024];
    for (int t = 0;t < 80;t++) for (int s = 0;s < 2;s++) for (int n = 1;n <= 9;n++)
        memset(file + ((t * 2 + s) * 9 + n - 1) * 512,Sum(t,s,n),512);
    FDCReset();
    FDCSelect(0,0);Check("Not ready",FDCIsReady(),0);
    Check("No such file",FDCInsert(0,"b.dsk"),0);
    size = 1000;Check("Wrong size",FDCInsert(0,"a.dsk"),0);size = SIZE;
    Check("Insert",FDCInsert(0,"a.dsk"),1);Check("Ready",FDCIsReady(),1);
    Command(0x00);Check("Track 0",FDCRead(0) & 0x15,0x04);

    Seek(37);Check("Track",FDCRead(1),37);Check("Not track 0",FDCRead(0) & 4,0);
    FDCSelect(0,1);FDCWrite(2,5);Command(0x80);
    Check("Bytes",Read(data),512);Check("The sector",data[0] == Sum(37,1,5) && data[511] == Sum(37,1,5),1);Check("Status",FDCRead(0) & 0x7F,0);
    FDCWrite(2,10);Command(0x80);Check("No sector 10",FDCRead(0) & 0x11,0x10);
    FDCWrite(2,8);Command(0x90);Check("Several",Read(data),1024);Check("Then not found",FDCRead(0) & 0x11,0x10);

    FDCWrite(2,3);Command(0xA0);
    for (int i = 0;i < 512;i++) { Check("DRQ",FDCRead(0) & 3,3);FDCWrite(3,i); }
    Check("Written",FDCRead(0) & 0x7F,0);
    const uint8_t *where = file + ((37 * 2 + 1) * 9 + 2) * 512;
    Check("Not in the file yet",where[1],Sum(37,1,3));
    for (int i = 0;i < 60;i++) FDCUpdate();
    Check("Now it is",where[1] == 1 && where[255] == 255 && where[511] == 255,1);Check("One track saved",writes,1);
    Check("Its neighbour isn't changed",where[512],Sum(37,1,4));

    Command(0x80);FDCRead(3);Command(0xD0);Check("Stopped",FDCRead(0) & 3,0);

    //  Format : a track of side 0, with its marks, IDs and data
    FDCSelect(0,0);Seek(2);Command(0xF0);
    int n = 0;
    #define PUT(d,c) for (int i = 0;i < (c);i++,n++) FDCWrite(3,d)
    PUT(0x4E,60);
    for (int s = 1;s <= 9;s++) {
        PUT(0,12);PUT(0xF5,3);PUT(0xFE,1);PUT(2,1);PUT(0,1);PUT(s,1);PUT(2,1);PUT(0xF7,1);PUT(0x4E,22);
        PUT(0,12);PUT(0xF5,3);PUT(0xFB,1);PUT(0xE0 + s,512);PUT(0xF7,1);PUT(0x4E,40);
    }
    const int rest = 6250 - n;
    PUT(0x4E,rest);
    Check("Formatted",FDCRead(0) & 0x7F,0);
    FDCWrite(2,7);Command(0x80);Read(data);Check("Sector 7",data[300],0xE7);
    FDCFlush();Check("In the file",file[(2 * 18 + 6) * 512],0xE7);

    isProtected = true;FDCInsert(0,"a.dsk");Seek(2);Command(0xA0);Check("Protected",FDCRead(0) & 0x41,0x40);
    FDCInsert(0,"");Check("Taken out",FDCIsReady(),0);
    printf("Disk : %d tests, %d wrong\n",tests,wrong);
    return wrong != 0;
}
