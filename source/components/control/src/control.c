// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      control.c
//      Purpose :   Control of the Flare One from the PC, over the serial link.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A program on the PC (source/scripts/control.py) sends commands over the serial
//      link : on the board the USB-C port the log uses, in the runtime a TCP port (-control).
//      They are done by CTLUpdate(), between the Flare One's frames.
//
//      A command is a line of text : a word, then its arguments, separated by spaces. Every
//      number, and every name or data, is in hex (names and data as two digits a byte), so
//      nothing needs quoting. The reply is a line : "OK", perhaps followed by a space and
//      the answer, or "ERR" and a message.
//
//      HELLO                       Start : the log is turned off. OK FLARECONTROL <version>
//      BYE                         End : the log is turned on again (also after 10s silence).
//      STATUS                      OK <paused> <frames left to run> <frame count>
//      DIR <dir>                   OK <entries> : each <D or F>:<size>:<name>, comma separated
//      READ <file> <offset> <n>    OK <data> : up to n bytes (n up to 4096) from offset
//      WRITE <file> <offset> <data>   Write into an existing file (extending it at its end)
//      ZERO <file> <offset> <n>    Write zeros, as WRITE
//      CREATE <file>               A new empty file (replacing any)
//      DELETE <file>               Delete a file, or an empty directory
//      RENAME <old> <new>
//      MKDIR <dir>
//      REGS                        OK then AF BC DE HL IX IY SP PC, AF' BC' DE' HL', I R IM, 1 if interrupts are on, 1 if
//                                  halted, 1 if the interrupt line is held, and the four banks
//      SETREG <reg> <value>        One of the first eight
//      CHIPS                       OK <line> <screen, 1 or 2> <blitter running> <its commands> <writes> <DSP running> <its PC>
//                                  <instructions> <DAC values> <DMAs> <breaks in the sound>
//      PEEK <address> <n>          OK <data> : up to 4096 bytes, as the Z80 sees them now
//      POKE <address> <data>
//      MEM <address> <n>           The same, anywhere in the 1MB
//      MPOKE <address> <data>      (Not the ROM)
//      CLEAR                       Zeros in all the RAM, the DSP's too, and reset : as if just turned on
//      PORT <port> [<data>]        OK <data> : read a port (which can change it), or written
//      DSP <P or D> <address> <n>  OK <data> : n words, low byte first, of its program or data
//      RESET
//      START <address>             Ready to run a program there, that has yet to be put in memory. Then RESUME
//      LOAD <file>                 An .FL1 on the storage : load it and start it
//      TYPE <text>                 Type it
//      DISK <drive> [<name>]       OK <name> : what is in a drive (0 or 1), or put one in, or - for none
//      PAUSE, RESUME               Stop and start it
//      RUN <frames>                Run that many frames, then pause
//      SPEED [n]                   OK <n> : times real speed, 0 flat out
//      KEYS <modifiers> [codes]    Hold these USB keys (hex pairs, 6 at most), until the next KEYS
//      NETWORK [<in>]              OK <state> <address> : 0 off, 1 broken, 2 no cable, 3 no address,
//                                  4 ready. <in> 0 pretends that the cable is out, 1 in
//      REPORT <type> <id> <data>   Pretend that a USB device sent this : D (its descriptor), G
//                                  (a pad), U (unplugged) or M (mouse). id is its VID and PID
//      STATS                       OK <us> <Z80 cycles> <us busy> <frames> <drawn> <free memory>
//      SOUND                       OK <data> : the last 10ms played, 16 bit samples, left, right
//      TASKS                       OK <name>:<core>:<us>, ... since the last TASKS (the board)
//      LINE <y>                    OK <count><colour>... : a line of the display (720), count 3
//                                  digits, colour 6 (red, green, blue) ; or = as the one above
//

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "control_module.h"
#include "hid_module.h"
#include "hid_module_local.h"
#include "flare_machine.h"
#include "flareblit_module.h"
#include "flaredsp_module.h"
#include "wd1770_module.h"
#include "z80_module.h"
#include "network_module.h"
#include "keyboard_module.h"
#include "sound_module.h"
#include "storage_module.h"
#include "display_module.h"

#define VERSION         (1)
#define MAX_REPORT      (512)                                                       // and a USB report
#define MAX_DATA        (4096)                                                      // Bytes a command or reply carries
#define LINE_SIZE       (DSP_WIDTH * 9 + 64)                                        // (A LINE, with every pixel different)
#define TIMEOUT_MS      (10000)                                                     // Silence : the log comes back.
#define TIME_SLICE_MS   (20)                                                        // Longest CTLUpdate() runs for

static char *command = NULL;                                                        // The line coming in
static int commandLength = 0;
static char *reply;                                                                  // The line going out
static uint8_t *data;                                                               // (These are malloced : in PSRAM on the board.)
static bool connected = false;
static uint32_t lastCommand;

// *******************************************************************************************
//
//                                      Arguments
//
// *******************************************************************************************

static char *arguments[4];
static int argumentCount;

static bool waiting = false;                                                        // For the ROMs : there is no machine
#include "control_shared.h"

// *******************************************************************************************
//
//                                      The Flare One's commands
//
// *******************************************************************************************

static void _Registers(void) {
    const uint16_t words[] = { z80.af.w,z80.bc.w,z80.de.w,z80.hl.w,z80.ix.w,z80.iy.w,z80.sp.w,z80.pc,z80.af_.w,z80.bc_.w,z80.de_.w,z80.hl_.w };
    const uint8_t bytes[] = { z80.i,(z80.r & 0x7F) | (z80.r7 & 0x80),z80.im,z80.iff1,z80.halted,flare.interrupt,
                              flareMemory.bank[0],flareMemory.bank[1],flareMemory.bank[2],flareMemory.bank[3] };
    _Reply("OK");
    for (int i = 0;i < 12;i++) _AddText(" %04X",words[i]);
    for (int i = 0;i < 10;i++) _AddText(" %02X",bytes[i]);
}

static void _SetRegister(void) {
    static const struct { const char *name;uint16_t *value; } registers[] = {
        { "AF",&z80.af.w },{ "BC",&z80.bc.w },{ "DE",&z80.de.w },{ "HL",&z80.hl.w },{ "IX",&z80.ix.w },{ "IY",&z80.iy.w },
        { "SP",&z80.sp.w },{ "PC",&z80.pc }
    };
    uint32_t value;
    if (argumentCount < 3 || !_Number(2,&value)) { _Error("arguments",0);return; }
    for (int i = 0;i < 8;i++) if (strcasecmp(arguments[1],registers[i].name) == 0) {
        *registers[i].value = value;
        if (i == 7) z80.halted = false;
        _Reply("OK");return;
    }
    _Error("register",0);
}

static void _Chips(void) {
    const uint32_t values[] = { flare.line,(fvid.command1 & 0x40) ? 2 : 1,blt.running,blt.commands,blt.writes,flare.dspRunning,fdsp.pc,
                                fdsp.total,fdsp.outputs,fdsp.dmas,fsndBreaks };
    _Reply("OK");
    for (int i = 0;i < 11;i++) _AddText(" %X",values[i]);
}

/**
 * @brief      The Z80's 64K as an address in the 1MB, if it is to be.
 */
static uint32_t _Where(uint32_t a,bool isZ80) { return isZ80 ? (flareMemory.bank[(a >> 14) & 3] << 14) | (a & 0x3FFF) : a; }

static void _Peek(bool isZ80) {
    uint32_t address,count;
    if (!_Number(1,&address) || !_Number(2,&count) || count > MAX_DATA) { _Error("arguments",0);return; }
    for (uint32_t i = 0;i < count;i++) data[i] = MEMRead(_Where(address + i,isZ80));
    _Reply("OK ");
    _AddHex(data,count);
}

static void _Poke(bool isZ80) {
    uint32_t address;
    int count = _Bytes(2,data,MAX_DATA);
    if (!_Number(1,&address) || count < 0) { _Error("arguments",0);return; }
    for (int i = 0;i < count;i++) MEMWrite(_Where(address + i,isZ80),data[i]);
    _Reply("OK");
}

static void _Clear(void) {
    for (uint32_t a = FLARE_ROM_PAGES * FLARE_PAGE_SIZE;a < FLARE_PAGES * FLARE_PAGE_SIZE;a++) MEMWrite(a,0);
    for (int i = 0;i < FDSP_WORDS;i++) { fdspData[i] = 0;FDSPSetProgram(i,0); }
    FLAREReset();
    _Reply("OK");
}

static void _Port(void) {
    uint32_t port,value;
    if (!_Number(1,&port) || port > 0xFF) { _Error("arguments",0);return; }
    if (argumentCount > 2) {
        if (!_Number(2,&value)) { _Error("arguments",0);return; }
        if (port < 4) MEMSetBank(port,value); else flarePorts.write(port,value);
        _Reply("OK");
    } else { _Reply("OK");_AddText(" %02X",(port < 4) ? flareMemory.bank[port] : flarePorts.read(port)); }
}

static void _DSPMemory(void) {
    uint32_t address,count;
    if (argumentCount < 4 || !_Number(2,&address) || !_Number(3,&count) || count > MAX_DATA / 2) { _Error("arguments",0);return; }
    const bool isProgram = toupper(arguments[1][0]) == 'P';
    for (uint32_t i = 0;i < count;i++) {
        const uint16_t w = isProgram ? FDSPGetProgram(address + i) : fdspData[(address + i) & (FDSP_WORDS - 1)];
        data[i * 2] = w;data[i * 2 + 1] = w >> 8;
    }
    _Reply("OK ");
    _AddHex(data,count * 2);
}

static void _Start(void) {
    uint32_t address;
    if (!_Number(1,&address)) { _Error("arguments",0);return; }
    FLAREStart(address);
    _Reply("OK");
}

static void _Load(void) {
    char name[FS_MAXFILENAMESIZE+1];
    if (!_Name(1,name) || !FLARELoadFile(name)) _Error("load",0); else _Reply("OK");
}

/**
 * @brief      MOUSE dx dy buttons : as if it had moved. dx and dy are 16 bits, signed.
 */
static void _Mouse(void) {
    uint32_t x = 0,y = 0,b = 0;
    if (!_Number(1,&x) || !_Number(2,&y)) { _Error("arguments",0);return; }
    _Number(3,&b);
    uint8_t report[9] = { x,x >> 8,y,y >> 8,0,0,b & 1,(b >> 1) & 1,(b >> 2) & 1 };
    USBREPORT r = { .type = 'M',.data = report,.length = sizeof(report) };
    HIDProcessMouseReport(&r);
    _Reply("OK");
}

/**
 * @brief      JOYSTICK bits : hold it. 1 up, 2 down, 4 left, 8 right, 10 fire ; 0 lets go.
 */
static void _Joystick(void) {
    uint32_t bits;
    if (!_Number(1,&bits) || bits > 0x1F) { _Error("arguments",0);return; }
    KEYHoldJoystick(bits);
    _Reply("OK");
}

static void _Type(void) {
    int count = _Bytes(1,data,MAX_DATA - 1);
    if (count < 0) { _Error("arguments",0);return; }
    data[count] = '\0';
    KEYType((char *)data);
    _Reply("OK");
}

static void _Speed(void) {
    uint32_t n;
    if (argumentCount > 1) {
        if (!_Number(1,&n) || n > FLARE_MAX_SPEED) { _Error("arguments",0);return; }
        FLARESetSpeed(n);
    }
    _Reply("OK");_AddText(" %X",FLAREGetSpeed());
}

static void _Run(void) {
    uint32_t frames;
    if (!_Number(1,&frames)) { _Error("arguments",0);return; }
    FLARERunFrames(frames);
    FLAREDrawNextFrame();                                                              // (So a picture is of now.)
    _Reply("OK");
}

static void _Disk(void) {
    char name[FS_MAXFILENAMESIZE+1];
    uint32_t drive;
    if (!_Number(1,&drive) || drive >= FDC_DRIVES) { _Error("drive",0);return; }
    if (argumentCount > 2 && (!_Name(2,name) || !FDCInsert(drive,(strcmp(name,"-") == 0) ? "" : name))) { _Error("open",0);return; }
    _Reply("OK ");
    _AddHex((const uint8_t *)FDCWhere(drive),strlen(FDCWhere(drive)));
}

static void _Statistics(void) {
    const FLARESTATISTICS *s = FLAREGetStatistics();
    snprintf(reply,LINE_SIZE,"OK %llX %llX %llX %X %X %X",(unsigned long long)COMClockMicroseconds(),
             (unsigned long long)z80.totalCycles,(unsigned long long)s->busy,(unsigned)s->frames,(unsigned)s->drawn,
             (unsigned)COMGetFreeSystemMemory());
}

// *******************************************************************************************
//
//                                      Commands
//
// *******************************************************************************************

static void _Execute(void) {
    argumentCount = 0;                                                              // Split into words.
    char *p = command;
    while (*p != '\0' && argumentCount < 4) {
        while (*p == ' ') p++;
        if (*p == '\0') break;
        arguments[argumentCount++] = p;
        while (*p != ' ' && *p != '\0') p++;
        if (*p == ' ') *p++ = '\0';
    }
    if (argumentCount == 0) return;                                                 // (Blank : no reply.)
    char *word = arguments[0];
    for (char *q = word;*q != '\0';q++) *q = toupper(*q);
    if (strcmp(word,"HELLO") == 0) {
        connected = true;COMSetLogging(false);
        snprintf(reply,LINE_SIZE,"OK FLARECONTROL %d",VERSION);
    } else if (!connected) {                                                        // Anything else first : ignored.
        return;
    } else if (waiting && strcmp(word,"STATUS") == 0) { _Reply("OK 1 0 0");         // Paused
    } else if (waiting && !_IsForFiles(word)) { _Error("it is waiting for its ROMs",0);
    } else if (strcmp(word,"BYE") == 0) { _Reply("OK"); }
    else if (strcmp(word,"STATUS") == 0) { _Reply("OK");_AddText(" %d",FLAREIsPaused());_AddText(" %X",FLAREFramesLeft());_AddText(" %X",FLAREGetStatistics()->frames); }
    else if (strcmp(word,"REGS") == 0) _Registers();
    else if (strcmp(word,"SETREG") == 0) _SetRegister();
    else if (strcmp(word,"PEEK") == 0) _Peek(true);
    else if (strcmp(word,"POKE") == 0) _Poke(true);
    else if (strcmp(word,"MEM") == 0) _Peek(false);
    else if (strcmp(word,"MPOKE") == 0) _Poke(false);
    else if (strcmp(word,"CLEAR") == 0) _Clear();
    else if (strcmp(word,"PORT") == 0) _Port();
    else if (strcmp(word,"CHIPS") == 0) _Chips();
    else if (strcmp(word,"DSP") == 0) _DSPMemory();
    else if (strcmp(word,"TYPE") == 0) _Type();
    else if (strcmp(word,"MOUSE") == 0) _Mouse();
    else if (strcmp(word,"JOYSTICK") == 0) _Joystick();
    else if (strcmp(word,"START") == 0) _Start();
    else if (strcmp(word,"LOAD") == 0) _Load();
    else if (strcmp(word,"RESET") == 0) { FLAREReset();_Reply("OK"); }
    else if (strcmp(word,"DISK") == 0) _Disk();
    else if (strcmp(word,"PAUSE") == 0) { FLAREPause(true);FLAREDrawNextFrame();_Reply("OK"); }
    else if (strcmp(word,"RESUME") == 0) { FLAREPause(false);_Reply("OK"); }
    else if (strcmp(word,"RUN") == 0) _Run();
    else if (strcmp(word,"SPEED") == 0) _Speed();
    else if (strcmp(word,"STATS") == 0) _Statistics();
    else if (_SharedCommand(word)) { }
    else _Error("unknown command",0);
    strcat(reply,"\n");
    COMSerialWriteBlock((const uint8_t *)reply,strlen(reply));
    if (strcmp(word,"BYE") == 0) { connected = false;COMSetLogging(true); }
}

/**
 * @brief      Do any commands that have come in, for up to 20ms.
 */
void CTLUpdate(void) {
    uint32_t start = COMClock();
    int c;
    if (command == NULL) {
        char *lines = malloc(LINE_SIZE * 2 + MAX_DATA);
        if (lines == NULL) return;
        command = lines;reply = lines + LINE_SIZE;data = (uint8_t *)(lines + LINE_SIZE * 2);
    }
    while (COMClock() - start < TIME_SLICE_MS && (c = COMSerialRead()) >= 0) {
        if (c == '\n' || c == '\r') {
            command[commandLength] = '\0';
            if (commandLength > 0) {
                _Execute();
                lastCommand = COMClock();                                           // (Afterwards, as some take a while.)
            }
            commandLength = 0;
        } else if (commandLength < LINE_SIZE - 1) {
            command[commandLength++] = c;
        }
    }
    if (connected && COMClock() - lastCommand > TIMEOUT_MS) {                       // Gone quiet : the log back.
        connected = false;COMSetLogging(true);
    }
}
