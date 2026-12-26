// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      wd1770.c
//      Purpose :   The WD1770 disk controller, and two drives.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      From the Enterprise emulator's enterprise_disk.c.
//
//      A disk is a file of 720K : 80 tracks, each of side 0's 9 sectors, then side 1's. It is all read
//      when it is put in. A command is done at once, and its data goes a byte at a time through the data
//      register, with no timing. What is written goes to the file a moment later, a track at a time.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "wd1770_module.h"

#define SECTOR_SIZE     (512)
#define SECTORS         (9)                                                         // On a side
#define SIDES           (2)
#define TRACKS          (80)
#define TRACK_SIZE      (SECTOR_SIZE * SECTORS)                                     // Of one side
#define IMAGE_SIZE      (TRACK_SIZE * SIDES * TRACKS)
#define LAST_TRACK      (83)                                                        // The furthest the head goes
#define SAVE_AFTER      (25)                                                        // Frames with nothing written
#define MOTOR_FRAMES    (100)

typedef struct {
    uint8_t     *image;                                                             // NULL for no disk
    char        name[FS_MAXFILENAMESIZE+1];
    bool        readOnly;
    bool        dirty[TRACKS * SIDES];                                              // Tracks to save
    bool        anyDirty;
    int         head;                                                               // The track the head is on
} DRIVE;

static DRIVE drives[FDC_DRIVES];
static int selected = -1,side = 0;
static uint8_t status,trackReg,sectorReg,dataReg,command;
static bool drq = false,stepIn = true,multiple;
static int motor = 0,quiet = 0;                                                     // Frames

enum { XFER_NONE,XFER_READ,XFER_WRITE,XFER_ADDRESS,XFER_FORMAT };
static int transfer = XFER_NONE,transferPos,transferSize;
static uint8_t *transferData;
static uint8_t addressBytes[6];

static uint8_t formatId[4];                                                         // Write track's state
static int formatState,formatMarks,formatCount;
static uint8_t *formatTo;

enum { S_BUSY = 0x01,S_DRQ = 0x02,S_LOST = 0x04,S_TRACK0 = 0x04,S_NOTFOUND = 0x10,S_SPUN = 0x20,S_PROTECTED = 0x40,S_MOTOR = 0x80 };

// *******************************************************************************************
//
//                                          The disks
//
// *******************************************************************************************

/**
 * @brief      Save the tracks that have been written.
 */
static void _Save(DRIVE *d) {
    if (d->image == NULL || !d->anyDirty) return;
    d->anyDirty = false;
    int32_t h = FSOpenMode(d->name,FSMODE_READ | FSMODE_WRITE);
    bool ok = h >= 0;
    for (int t = 0;t < TRACKS * SIDES && ok;t++) {
        if (!d->dirty[t]) continue;
        ok = FSSeek(h,t * TRACK_SIZE) >= 0 && FSWrite(h,d->image + t * TRACK_SIZE,TRACK_SIZE) == TRACK_SIZE;
        if (ok) d->dirty[t] = false;
    }
    if (h >= 0 && FSClose(h) < 0) ok = false;
    if (!ok) LOG("%s can't be written",d->name);
}

void FDCFlush(void) { for (int i = 0;i < FDC_DRIVES;i++) _Save(&drives[i]); }

void FDCUpdate(void) {
    if (motor > 0) { motor--;STGLoading(); }
    if (quiet > 0 && --quiet == 0) FDCFlush();
}

/**
 * @brief      Put a disk in a drive. What is there is only taken out if the new one can be read.
 */
bool FDCInsert(int drive,const char *name) {
    if (drive < 0 || drive >= FDC_DRIVES || strlen(name) > FS_MAXFILENAMESIZE) return false;
    DRIVE *d = &drives[drive];
    uint8_t *image = NULL;
    FSOBJECTINFO info;
    char file[FS_MAXFILENAMESIZE+1];
    strcpy(file,name);
    _Save(d);
    if (name[0] != '\0') {
        int32_t h = FSOpenMode(file,FSMODE_READ);
        if (h < 0) return false;
        const int32_t size = FSSize(h);
        if (size == IMAGE_SIZE) image = malloc(IMAGE_SIZE);
        const bool ok = image != NULL && FSRead(h,image,IMAGE_SIZE) == IMAGE_SIZE;
        FSClose(h);
        if (!ok) { free(image);return false; }
    }
    free(d->image);
    memset(d->dirty,0,sizeof(d->dirty));
    d->image = image;d->anyDirty = false;
    d->readOnly = image != NULL && FSStatus(file,&info) >= 0 && info.isProtected;
    strcpy(d->name,file);
    return true;
}

const char *FDCWhere(int drive) { return (drive < 0 || drive >= FDC_DRIVES) ? "" : drives[drive].name; }

void FDCSelect(int drive,int newSide) {
    if (drive >= FDC_DRIVES) drive = -1;
    if (drive != selected && transfer != XFER_NONE) { status = S_LOST;transfer = XFER_NONE;drq = false; }
    selected = drive;side = newSide & 1;
}

static DRIVE *_Drive(void) { return (selected >= 0 && drives[selected].image != NULL) ? &drives[selected] : NULL; }
bool FDCIsReady(void) { return _Drive() != NULL; }

void FDCReset(void) {
    FDCFlush();
    selected = -1;side = 0;
    status = trackReg = dataReg = command = 0;sectorReg = 1;
    drq = false;transfer = XFER_NONE;stepIn = true;motor = 0;
}

// *******************************************************************************************
//
//                                      The commands
//
// *******************************************************************************************

static void _Finish(uint8_t flags) {
    status = (status & ~(S_BUSY | S_DRQ)) | flags;
    drq = false;transfer = XFER_NONE;
}

static void _Begin(int mode,uint8_t *data,int size) {
    transfer = mode;transferData = data;transferPos = 0;transferSize = size;
    drq = true;
}

static void _Written(DRIVE *d) {
    d->dirty[d->head * SIDES + side] = d->anyDirty = true;
    quiet = SAVE_AFTER;
}

static uint8_t *_Sector(DRIVE *d,int track,int sector) {                            // NULL if there isn't one
    if (d == NULL || track != d->head || track >= TRACKS || sector < 1 || sector > SECTORS) return NULL;
    return d->image + ((track * SIDES + side) * SECTORS + sector - 1) * SECTOR_SIZE;
}

static bool _StartSector(int mode) {
    uint8_t *data = _Sector(_Drive(),trackReg,sectorReg);
    if (data == NULL) return false;
    _Begin(mode,data,SECTOR_SIZE);
    return true;
}

static void _Move(DRIVE *d,int by) {
    if (d == NULL) return;
    d->head += by;
    if (d->head < 0) d->head = 0;
    if (d->head > LAST_TRACK) d->head = LAST_TRACK;
}

/**
 * @brief      Restore, seek and step. The head moves at once.
 */
static void _TypeI(uint8_t n) {
    DRIVE *d = _Drive();
    status = S_SPUN;
    if ((n & 0xF0) == 0x00) { trackReg = 0;_Move(d,-LAST_TRACK); }
    else if ((n & 0xF0) == 0x10) { _Move(d,dataReg - trackReg);trackReg = dataReg; }
    else {
        if ((n & 0xE0) == 0x40) stepIn = true;
        if ((n & 0xE0) == 0x60) stepIn = false;
        if (n & 0x10) trackReg += stepIn ? 1 : -1;
        _Move(d,stepIn ? 1 : -1);
    }
    if ((n & 0x04) && (d == NULL || trackReg != d->head || d->head >= TRACKS)) status |= S_NOTFOUND;
    _Finish(0);
}

static void _TypeII(uint8_t n) {
    DRIVE *d = _Drive();
    const bool write = (n & 0x20) != 0;
    status = S_BUSY;multiple = (n & 0x10) != 0;
    if (write && d != NULL && d->readOnly) { _Finish(S_PROTECTED);return; }
    if (!_StartSector(write ? XFER_WRITE : XFER_READ)) _Finish(S_NOTFOUND);
}

static void _TypeIII(uint8_t n) {
    DRIVE *d = _Drive();
    const bool there = d != NULL && d->head < TRACKS;
    status = S_BUSY;
    switch (n & 0xF0) {
        case 0xC0:                                                                  // Read address
            if (!there) { _Finish(S_NOTFOUND);return; }
            addressBytes[0] = d->head;addressBytes[1] = side;addressBytes[2] = 1;
            addressBytes[3] = 2;addressBytes[4] = addressBytes[5] = 0;
            sectorReg = d->head;                                                    // (As the WD1770 does.)
            _Begin(XFER_ADDRESS,addressBytes,sizeof(addressBytes));
            break;
        case 0xF0:                                                                  // Write track
            if (!there) { _Finish(S_NOTFOUND);return; }
            if (d->readOnly) { _Finish(S_PROTECTED);return; }
            formatState = formatMarks = formatCount = 0;
            _Begin(XFER_FORMAT,NULL,6250);
            break;
        default:
            LOG("The WD1770's read track isn't done");
            _Finish(S_NOTFOUND);
            break;
    }
}

/**
 * @brief      A byte of a track being formatted. It finds F5 F5 F5 FE and a sector's ID, and F5 F5 F5 FB and its data.
 */
static void _FormatByte(uint8_t b) {
    if (formatState == 1) {
        formatId[formatCount++] = b;
        if (formatCount == 4) formatState = 0;
    } else if (formatState == 2) {
        if (formatTo != NULL) *formatTo++ = b;
        if (++formatCount == SECTOR_SIZE) formatState = 0;
    } else if (b == 0xF5) formatMarks++;
    else {
        if (formatMarks >= 3 && b == 0xFE) { formatState = 1;formatCount = 0; }
        if (formatMarks >= 3 && b == 0xFB) { formatState = 2;formatCount = 0;formatTo = _Sector(_Drive(),formatId[0],formatId[2]); }
        formatMarks = 0;
    }
}

/**
 * @brief      A byte has gone. At the end of a sector there may be another, and then it is done.
 */
static void _NextByte(void) {
    if (++transferPos < transferSize) return;
    DRIVE *d = _Drive();
    const int mode = transfer;
    if (d != NULL && (mode == XFER_WRITE || mode == XFER_FORMAT)) _Written(d);
    if ((mode == XFER_READ || mode == XFER_WRITE) && multiple) {
        sectorReg++;
        if (_StartSector(mode)) return;
        _Finish(S_NOTFOUND);return;                                                 // As the real one, past the last
    }
    _Finish(0);
}

static void _Command(uint8_t n) {
    if ((n & 0xF0) == 0xD0) {                                                       // Force interrupt : stop
        DRIVE *d = _Drive();
        if (d != NULL && (transfer == XFER_FORMAT || transfer == XFER_WRITE)) _Written(d);
        _Finish(0);
        if (command & 0x80) status = S_SPUN;
        command = 0;
        return;
    }
    if (status & S_BUSY) return;
    command = n;drq = false;motor = MOTOR_FRAMES;
    if (!(n & 0x80)) _TypeI(n);
    else if (!(n & 0x40)) _TypeII(n);
    else _TypeIII(n);
}

// *******************************************************************************************
//
//                                          Its ports
//
// *******************************************************************************************

uint8_t FDCRead(int port) {
    DRIVE *d = _Drive();
    switch (port) {
        case 0: {
            uint8_t n = (status & ~(S_MOTOR | S_DRQ)) | (motor > 0 || (status & S_BUSY) ? S_MOTOR : 0);
            if (command & 0x80) return n | (drq ? S_DRQ : 0);
            static int index = 0;                                                   // After a type I, the index pulse, now and then
            if (d != NULL && motor > 0 && (++index & 63) == 0) n |= S_DRQ;
            return (n & ~S_TRACK0) | ((d != NULL && d->head == 0) ? S_TRACK0 : 0);
        }
        case 1: return trackReg;
        case 2: return sectorReg;
    }
    if (drq && (transfer == XFER_READ || transfer == XFER_ADDRESS)) { dataReg = transferData[transferPos];_NextByte(); }
    return dataReg;
}

void FDCWrite(int port,uint8_t data) {
    switch (port) {
        case 0: _Command(data);break;
        case 1: if (!(status & S_BUSY)) trackReg = data;break;
        case 2: if (!(status & S_BUSY)) sectorReg = data;break;
        case 3:
            dataReg = data;
            if (drq && transfer == XFER_WRITE) { transferData[transferPos] = data;_NextByte(); }
            else if (drq && transfer == XFER_FORMAT) { _FormatByte(data);_NextByte(); }
            break;
    }
}
