// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The Flare One.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      In the runtime, these options can be given :
//
//          -a -b <file>        The disk in a drive : 720K, on the storage
//          -load <file>        An .FL1 program (from the PC, not the storage) : loaded and run
//          -genlock <file>     A picture (a 256 x 256 PPM file, from the PC) to be behind the Flare One's
//          -keypad             The keypad is the joystick
//          -speed <n>          Run at n times the speed, 1-16 ; 0 is flat out
//          -frames <n>         Run for n frames, then close
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -dump <file>        Save all 1MB when it closes
//          -sound <file>       Save what is played (a WAV file on the PC), with -frames
//          -type <text>        Type this once it is ready. \n is RETURN, \w waits a second
//          -debug              Start stopped, in the debugger (Scroll Lock)
//

#include "storage_module.h"
#include "flare.h"
#include "flare_machine.h"
#include "wd1770_module.h"
#include "control_module.h"
#include "input.h"
#include "menu.h"
#include "roms_module.h"
#include <string.h>
#include <stdlib.h>
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define FLAT_OUT_US     (14000)
#define READY_FRAMES    (100)                                                       // The ROM's keyboard is, by then
#ifdef RUNTIME
#define FIRST_DISK      "/system.dsk"
#else
#define FIRST_DISK      STG_ROMS "flare-one/system.dsk"
#endif

static ROMFILE roms[] = { { "FL1_ROM0_0000.rom",FLARE_PAGE_SIZE },{ "FL1_ROM1_CC00.rom",FLARE_PAGE_SIZE },{ NULL } };

static int speed = -1;
static const char *disks[FDC_DRIVES];
static uint32_t framesWanted = 0;
static const char *pictureFile = NULL,*dumpFile = NULL,*typeText = NULL,*loadFile = NULL,*genlockFile = NULL,*soundFile = NULL;
static FILE *sound = NULL;
static uint32_t soundFrames = 0;

static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *option = COMArgument(i),*value = COMArgument(i + 1);
        #ifdef CPU_DEBUGGER
        if (strcmp(option,"-debug") == 0) DBGStartStopped();
        #endif
        if (strcmp(option,"-keypad") == 0) INPSetKeypad(1);
        if (value == NULL) continue;
        if (strcmp(option,"-a") == 0) disks[0] = value;
        if (strcmp(option,"-b") == 0) disks[1] = value;
        if (strcmp(option,"-load") == 0) loadFile = value;
        if (strcmp(option,"-genlock") == 0) genlockFile = value;
        if (strcmp(option,"-speed") == 0) speed = atoi(value);
        if (strcmp(option,"-frames") == 0) framesWanted = atoi(value);
        if (strcmp(option,"-screenshot") == 0) pictureFile = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-sound") == 0) soundFile = value;
        if (strcmp(option,"-type") == 0) typeText = value;
    }
}

static bool _SavePicture(void) {
    FILE *f = fopen(pictureFile,"wb");
    if (f == NULL) { LOG("Can't write %s",pictureFile);return false; }
    VIDRedraw();FLARERunFrame(true);
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

static bool _SaveMemory(void) {
    FILE *f = fopen(dumpFile,"wb");
    if (f == NULL) { LOG("Can't write %s",dumpFile);return false; }
    for (int p = 0;p < FLARE_PAGES;p++) fwrite(flareMemory.read[p],1,FLARE_PAGE_SIZE,f);
    return fclose(f) == 0;
}

/**
 * @brief      The sound of a frame, for -sound, as nothing else is taking it. At the end, finish the file.
 */
static void _SaveSound(bool end) {
    const int rate = SNDGetSampleFrequency(),frames = rate / 50;
    if (sound == NULL) {
        sound = fopen(soundFile,"wb");
        if (sound == NULL) { LOG("Can't write %s",soundFile);soundFile = NULL;return; }
        for (int i = 0;i < 44;i++) fputc(0,sound);
    }
    if (!end) {
        static int16_t samples[2000 * 2];
        FSNDFill(samples,frames);
        fwrite(samples,4,frames,sound);soundFrames += frames;
        return;
    }
    const uint32_t size = soundFrames * 4;
    const uint32_t header[11] = { 0x46464952,size + 36,0x45564157,0x20746D66,16,0x00020001,rate,rate * 4,0x00100004,0x61746164,size };
    fseek(sound,0,SEEK_SET);fwrite(header,4,11,sound);fclose(sound);
}

/**
 * @brief      All of a file from the PC.
 */
static uint8_t *_ReadFile(const char *name,int *size) {
    FILE *f = fopen(name,"rb");
    if (f == NULL) { LOG("There is no %s",name);return NULL; }
    fseek(f,0,SEEK_END);*size = ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *data = malloc(*size + 1);
    if (data != NULL) { *size = fread(data,1,*size,f);data[*size] = '\0'; }
    fclose(f);
    return data;
}

static bool _Load(void) {
    int size;
    uint8_t *data = _ReadFile(loadFile,&size);
    const bool ok = data != NULL && FLARELoad(data,size);
    if (!ok) LOG("%s can't be run",loadFile);
    free(data);
    return ok;
}

static void _Genlock(void) {
    int size,width,height,most,used;
    char *data = (char *)_ReadFile(genlockFile,&size);
    if (data == NULL) return;
    uint32_t *picture = malloc(256 * 256 * sizeof(uint32_t));
    if (picture != NULL && sscanf(data,"P6 %d %d %d%n",&width,&height,&most,&used) == 3 && width == 256 && height == 256 && size >= used + 1 + 256 * 256 * 3) {
        const uint8_t *p = (uint8_t *)data + used + 1;
        for (int i = 0;i < 256 * 256;i++,p += 3) picture[i] = (p[0] << 16) | (p[1] << 8) | p[2];
        fvidOutside = picture;
    } else { LOG("%s isn't a 256 x 256 PPM file",genlockFile);free(picture); }
    free(data);
}

#ifdef CPU_DEBUGGER
static uint8_t _Peek(uint16_t a) { return MEMRead((flareMemory.bank[a >> 14] << 14) | (a & 0x3FFF)); }
static uint8_t _ReadPage(int page,uint16_t a) { return flareMemory.read[page][a & 0x3FFF]; }

/**
 * @brief      The machine's own part of the debugger's screen : the banks, then the beam, and who is interrupting, the
 *             video or the keyboard.
 */
static void _Information(int line,char *buffer) {
    const uint8_t *b = flareMemory.bank;
    if (line == 0) sprintf(buffer,"BNK\t%02X %02X %02X %02X",b[0],b[1],b[2],b[3]);
    else if (line == 1) sprintf(buffer,"BX\t%d\tBY\t%d",FLAREBeamX(),flare.line);  // The beam
    else if (line == 2) sprintf(buffer,"VI\t%d",fvid.pending ? 1 : 0);              // Interrupts : the video's, and the keys'
    else if (line == 3) sprintf(buffer,"KI\t%d",KEYInterrupts() ? 1 : 0);
    else buffer[0] = '\0';
}
#endif

static void _Type(void) {
    char *text = strdup(typeText),*to = text;
    for (const char *p = typeText;*p != '\0';p++) {
        if (p[0] == '\\' && (p[1] == 'n' || p[1] == 'w')) { *to++ = (p[1] == 'n') ? '\n' : KEY_TYPE_WAIT;p++; }
        else *to++ = *p;
    }
    *to = '\0';
    KEYType(text);
    free(text);typeText = NULL;
}

int MAINPROGRAM(void) {
    STGInitialise();SETReadDisplay();                                               // (It says what the display is.)
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    NETInitialise();
    if (!FLAREInitialise()) { LOG("Not enough memory");return 1; }                  // (Before the network and USB break the memory up.)
    CTLSetWaiting(true);
    if (!ROMLoad("flare-one",roms,CTLUpdate)) return 1;
    FLARESetROMs(roms[0].data,roms[1].data);
    ROMFree(&roms[0]);ROMFree(&roms[1]);
    CTLSetWaiting(false);
    _Options();
    if (FSNDInitialise(SNDGetSampleFrequency()) && soundFile == NULL) SNDSetSource(FSNDFill);
    INPInitialise();
    SETSetVolume(SETGetVolume());
    SETLoad();
    #ifdef CPU_DEBUGGER
    DBGSetMachine(_Peek,_Information,FLAREReset);
    DBGSetPages(_ReadPage,FLARE_PAGES,FLARE_RAM_PAGE);
    DBGSetIdle(CTLUpdate);                                                          // Commands work in it too.
    #endif
    if (disks[0] == NULL && FDCWhere(0)[0] == '\0') FDCInsert(0,FIRST_DISK);
    for (int i = 0;i < FDC_DRIVES;i++) if (disks[i] != NULL && !FDCInsert(i,disks[i])) LOG("%s isn't a 720K disk on the storage",disks[i]);
    if (genlockFile != NULL) _Genlock();
    if (loadFile != NULL && !_Load()) return 1;
    if (speed >= 0) FLARESetSpeed(speed);
    #ifndef RUNTIME
    LOG("Internal memory : %d free, %d of it for DMA",(int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
    #endif
    LOG("Flare One started");
    FLARESTATISTICS *s = FLAREGetStatistics(),last = *s;
    while (COMAppRunning()) {
        const uint64_t from = COMClockMicroseconds();
        bool enough = false;
        CTLUpdate();
        if (MENUpdate()) { COMUpdate();continue; }
        INPUpdate();
        while (FLAREUpdate()) {
            enough = framesWanted != 0 && s->frames >= framesWanted;
            if (typeText != NULL && s->frames >= READY_FRAMES) _Type();
            if (soundFile != NULL) _SaveSound(false);
            if (s->frames % 500 == 0 && framesWanted == 0) {
                LOG("%d%% busy, %d of 500 drawn, %dus out of step",(int)((s->busy - last.busy) / (500 * 200)),(int)(s->drawn - last.drawn),s->outOfStep);
                last = *s;
            }
            if (enough || FLAREGetSpeed() != 0 || COMClockMicroseconds() - from >= FLAT_OUT_US) break;
        }
        if (enough) break;
        COMUpdate();
    }
    FDCFlush();
    if (soundFile != NULL) _SaveSound(true);
    if (pictureFile != NULL && !_SavePicture()) return 1;
    if (dumpFile != NULL && !_SaveMemory()) return 1;
    return 0;
}
