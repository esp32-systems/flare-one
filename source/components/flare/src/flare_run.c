// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_run.c
//      Purpose :   Running the Flare One in real time, or faster.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "flare_machine.h"
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
#endif

#define SEEN_US         (16000)                                                     // Faster than real : drawn this often,
#define LATE_US         (40000)                                                     // and when late, this often

static int speed = 1;
static bool paused = false,drawNext = false;
static uint32_t framesLeft = 0;                                                     // Paused, but run these first
static uint64_t startTime = 0,framesSince = 0;                                      // The next is due at the start + these
static FLARESTATISTICS statistics;

/**
 * @brief      Keep in step with the display, if its frames are as long as the Flare One's (or nearly) : each is begun a
 *             little before the display gets to it. Drawing is quicker than that is shown, and later than the one
 *             before, so a picture is never seen half drawn.
 */
#define BEFORE_US       (1800)                                                      // Before the display's sync
#define NEARLY_US       (100)                                                       // How different they can be
#define NUDGE_US        (100)                                                       // The most a frame is moved

static void _KeepInStep(uint64_t due,uint32_t frameTime) {
    uint64_t sync;
    uint32_t period;
    statistics.outOfStep = -1;
    if (speed != 1 || !DSPGetSync(&sync,&period) || abs((int)period - (int)frameTime) > NEARLY_US) return;
    int late = (int)((int64_t)(due - sync) % (int)period) + BEFORE_US;              // How long after the ideal time
    late %= (int)period;
    if (late > (int)period / 2) late -= period;
    if (late < -(int)period / 2) late += period;
    statistics.outOfStep = abs(late);
    int move = -late / 8;
    if (move > NUDGE_US) move = NUDGE_US;
    if (move < -NUDGE_US) move = -NUDGE_US;
    if (move == 0) move = -late;
    startTime += move;
}

static void _StartAgain(void) { startTime = COMClockMicroseconds();framesSince = 0; }

void FLARESetSpeed(int times) {
    speed = (times < 0) ? 0 : (times > FLARE_MAX_SPEED) ? FLARE_MAX_SPEED : times;
    _StartAgain();
}
int FLAREGetSpeed(void) { return speed; }

void FLAREPause(bool on) { paused = on;framesLeft = 0;_StartAgain(); }
bool FLAREIsPaused(void) { return paused; }
void FLARERunFrames(uint32_t frames) { FLAREPause(true);framesLeft = frames; }
uint32_t FLAREFramesLeft(void) { return framesLeft; }
void FLAREDrawNextFrame(void) { drawNext = true;VIDRedraw(); }
FLARESTATISTICS *KEEPINRAM(FLAREGetStatistics)(void) { return &statistics; }

/**
 * @brief      Run a frame if it is time for one. Call it all the time.
 */
bool FLAREUpdate(void) {
    static uint64_t lastDrawn = 0;
    if (paused && framesLeft == 0) return false;
    const uint64_t now = COMClockMicroseconds();
    bool draw = true;
    if (speed != 0) {
        const uint64_t frameTime = FLARE_FRAME * 1000000ULL / FLARE_CLOCK;
        uint64_t due = startTime + framesSince * FLARE_FRAME * 1000000ULL / FLARE_CLOCK / speed;
        if (now < due) return false;
        if (now - due > frameTime * 10) { _StartAgain();due = now; }                // Far too late : start again from here.
        _KeepInStep(due,frameTime);
        draw = now - due < frameTime || now - lastDrawn >= LATE_US;
    }
    if (speed != 1) draw = now - lastDrawn >= SEEN_US;
    if (!VIDReady()) draw = false;                                                  // The machine never waits for the picture.
    if (drawNext || framesLeft == 1) { drawNext = false;draw = true; }              // (The last of some is what is looked at.)
    #ifdef CPU_DEBUGGER
    static bool wasShowing = false;                                                 // Don't draw over its screen.
    const bool isShowing = DBGIsShowing();
    if (isShowing) draw = false; else if (wasShowing) VIDRedraw();
    wasShowing = isShowing;
    #endif
    if (draw) { lastDrawn = now;statistics.drawn++; }
    FLARERunFrame(draw);
    framesSince++;statistics.frames++;
    statistics.busy += COMClockMicroseconds() - now;
    if (framesLeft != 0) framesLeft--;
    return true;
}
