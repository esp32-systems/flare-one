// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_video.c
//      Purpose :   Showing the picture, on core 1.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Core 0 queues a copy of each line, and core 1 draws it. The PC draws it at once. A line the same as
//      it was in the last frame isn't drawn.
//
//      512 pixels are doubled to 1024, with the border each side. The 256 lines fill the 720 : most are 3
//      high, and the others, evenly spread, 2.
//

#include <string.h>
#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "flare_machine.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define PICTURE         (FVID_WIDTH * 2 * DSP_BYTES_PER_PIXEL)                      // Bytes across
#define SIDE            ((DSP_STRIDE - PICTURE) / 2)                                // and of each border
#define ROW(y)          ((y) * DSP_HEIGHT / FVID_HEIGHT)

static bool drawing = false;
static volatile bool redraw = true;                                                 // The next frame, all of it
static FVIDLINE *seen;                                                              // The last frame's

static void *_Allocate(int size,bool internal) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | (internal ? MALLOC_CAP_INTERNAL : MALLOC_CAP_SPIRAM));
    #endif
}

static void _Border(uint32_t *to,uint32_t c) {
    for (int i = 0;i < SIDE / 12;i++,to += 3) { to[0] = c | (c << 24);to[1] = (c >> 8) | (c << 16);to[2] = (c >> 16) | (c << 8); }
}

/**
 * @brief      Draw a line, if it isn't what is there already.
 */
static void KEEPINRAM(_Do)(const FVIDLINE *l) {
    static bool all = false;
    const int y = l->line;
    if (y == 0) { all = redraw;redraw = false; }
    FVIDLINE *was = &seen[y];
    if (!all && memcmp(was,l,sizeof(FVIDLINE)) == 0) return;
    const bool sides = all || was->border != l->border || was->palette != l->palette;
    memcpy(was,l,sizeof(FVIDLINE));
    uint8_t *buffer = DSPRowBuffer();
    FVIDDrawLine(l,(uint32_t *)(buffer + SIDE));
    if (sides) {
        _Border((uint32_t *)buffer,fvidPalette[l->border]);
        _Border((uint32_t *)(buffer + SIDE + PICTURE),fvidPalette[l->border]);
    }
    DSPRowOutput(buffer,sides ? 0 : SIDE,sides ? DSP_STRIDE : PICTURE,ROW(y),ROW(y + 1) - ROW(y));
}

// *******************************************************************************************
//
//                                          The queue
//
// *******************************************************************************************

#ifdef RUNTIME

static bool _QueueInitialise(void) { return true; }
static void _Queue(const FVIDLINE *l) { _Do(l); }
bool VIDReady(void) { return true; }
void VIDFlush(void) { }

#else

#define JOBS_MOST       (128)                                                       // Powers of 2
#define JOBS_LEAST      (32)
#define LEAVE_FREE      (24 * 1024)                                                 // Of what DMA can use, for the SD card and so on
#define WAKE_AT         (8)                                                         // Waking the task costs more than queueing.
#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below the sound's and USB's

static FVIDLINE *jobs;
static int jobCount = JOBS_MOST;
static uint32_t added = 0,taken = 0;                                                // Ever
static bool sleeping = false;
static TaskHandle_t task = NULL;

#define GET(v)      __atomic_load_n(&(v),__ATOMIC_SEQ_CST)
#define SET(v,n)    __atomic_store_n(&(v),n,__ATOMIC_SEQ_CST)

static void KEEPINRAM(_Task)(void *arg) {
    while (true) {
        while (taken != GET(added)) { _Do(&jobs[taken % jobCount]);SET(taken,taken + 1); }
        SET(sleeping,true);                                                         // None : sleep, unless one came just now
        if (taken == GET(added)) ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        SET(sleeping,false);
    }
}

static void KEEPINRAM(_Wake)(void) { if (GET(sleeping)) xTaskNotifyGive(task); }

static void KEEPINRAM(_Queue)(const FVIDLINE *l) {
    if (added - GET(taken) >= jobCount) { _Wake();while (added - GET(taken) >= jobCount) { } }
    memcpy(&jobs[added % jobCount],l,sizeof(FVIDLINE));
    SET(added,added + 1);
    if (l->line == FVID_HEIGHT - 1 || added - GET(taken) >= WAKE_AT) _Wake();
}

bool KEEPINRAM(VIDReady)(void) { return GET(taken) == GET(added); }

/**
 * @brief      Wait until everything queued is drawn, as the frame buffer is wanted.
 */
void VIDFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    _Wake();
    while (!VIDReady()) vTaskDelay(1);
}

static bool _QueueInitialise(void) {
    const int together = heap_caps_get_largest_free_block(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    const int spare = heap_caps_get_free_size(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL) - LEAVE_FREE;
    const int space = (together < spare) ? together : spare;
    while (jobCount > JOBS_LEAST && jobCount * (int)sizeof(FVIDLINE) > space) jobCount /= 2;
    jobs = _Allocate(jobCount * sizeof(FVIDLINE),true);
    const bool internal = jobs != NULL;
    if (!internal) { jobCount = JOBS_MOST;jobs = _Allocate(jobCount * sizeof(FVIDLINE),false); }
    LOG("The video queue is %d lines of %d bytes, in %s memory. %d is free for DMA",jobCount,(int)sizeof(FVIDLINE),internal ? "internal" : "external",
        (int)heap_caps_get_free_size(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    if (jobs == NULL) return false;
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(VIDFlush);
    return true;
}

#endif

// *******************************************************************************************
//
//                                      What the machine calls
//
// *******************************************************************************************

bool VIDInitialise(void) {
    if (seen != NULL) return true;
    seen = _Allocate(FVID_HEIGHT * sizeof(FVIDLINE),false);
    return seen != NULL && _QueueInitialise();
}

void VIDRedraw(void) { redraw = true; }

void VIDStartFrame(bool draw) { drawing = draw; }

void KEEPINRAM(VIDEndLine)(int line) {
    static FVIDLINE l;                                                              // (All 0 between its parts, as it is compared)
    if (!drawing || line < FVID_TOP || line >= FVID_TOP + FVID_HEIGHT) return;
    FVIDCopyLine(line - FVID_TOP,&l);
    _Queue(&l);
}
