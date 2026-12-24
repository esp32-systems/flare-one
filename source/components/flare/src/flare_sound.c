// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_sound.c
//      Purpose :   Sound, from what the DSP sends to its DAC.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The DAC holds each side's last value. 8000 is the middle, as the demo's silence is that. (Bit 0 of the
//      general output mutes it.) Core 0 makes samples at the output's rate, each the average of what
//      was held during it, and puts them in a queue. The sound task takes them, a little quicker or slower
//      to keep the queue about as full as it should be, as the two clocks are never quite the same.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "sound_module.h"
#include "flare_machine.h"
#include "flaredsp_module.h"

#define QUEUE           (8192)                                                      // Pairs of samples, a power of 2
#define ONE             (65536)
#define LINE_TIME       (((int64_t)FLARE_LINE * ONE) / 2)                           // Of a line, in DSP instructions

static int16_t *samples = NULL;
static volatile uint32_t added = 0,taken = 0;
static uint32_t wanted;                                                             // How many it should have waiting
static int32_t each;                                                                // DSP instructions in a sample, 16.16
static int32_t level[2];                                                            // What is held
static int64_t sum[2];                                                              // of this sample so far
static int32_t done;                                                                // and how much of it there is
static uint32_t seen;                                                               // Of the DSP's outputs
static uint32_t lineStart;                                                          // The DSP's count then
static uint32_t position = 0;                                                       // The sound task's, between two samples
static bool playing = false;
uint32_t fsndBreaks = 0;

bool FSNDInitialise(int frequency) {
    if (samples == NULL) samples = calloc(QUEUE * 2,sizeof(int16_t));
    each = (int32_t)((int64_t)FLARE_CLOCK * ONE / 2 / frequency);
    wanted = frequency / 20;                                                        // 50ms
    FSNDReset();
    return samples != NULL;
}

void FSNDReset(void) {
    level[0] = level[1] = 0;sum[0] = sum[1] = 0;done = 0;
    seen = fdsp.outputs;lineStart = fdsp.total;
}

/**
 * @brief      Some time passes with these levels.
 */
static inline void _Pass(int32_t time) {
    while (time > 0) {
        const int32_t n = (time < each - done) ? time : each - done;
        for (int i = 0;i < 2;i++) sum[i] += (int64_t)level[i] * n;
        done += n;time -= n;
        if (done < each) return;
        if (added - __atomic_load_n(&taken,__ATOMIC_ACQUIRE) < QUEUE) {
            int16_t *s = samples + (added % QUEUE) * 2;
            s[0] = sum[0] / each;s[1] = sum[1] / each;
            __atomic_store_n(&added,added + 1,__ATOMIC_RELEASE);
        }
        sum[0] = sum[1] = 0;done = 0;
    }
}

void KEEPINRAM(FSNDLine)(void) {
    if (samples == NULL || each == 0) return;
    int32_t at = 0;
    while (seen != fdsp.outputs) {
        const FDSPOUTPUT *o = &fdspOutput[seen++ & (FDSP_DAC_QUEUE - 1)];
        int32_t time = (int32_t)(o->time - lineStart) * ONE;
        if (time < at) time = at;
        if (time > LINE_TIME) time = LINE_TIME;
        _Pass(time - at);at = time;
        if (!(flare.output & 1)) level[(o->side == FDSP_LEFT) ? 0 : 1] = (int16_t)(o->value ^ 0x8000);
    }
    if (flare.output & 1) level[0] = level[1] = 0;
    _Pass(LINE_TIME - at);
    lineStart = fdsp.total;
}

void FSNDGetLevels(int *left,int *right) { *left = level[0];*right = level[1]; }

/**
 * @brief      Fill the output. If it runs out, it waits until there are enough again.
 */
void KEEPINRAM(FSNDFill)(int16_t *stereo,int frames) {
    uint32_t have = __atomic_load_n(&added,__ATOMIC_ACQUIRE) - taken;
    if (have > wanted * 3) { taken = added - wanted;have = wanted;fsndBreaks++; }  // Far too many : it is flat out
    if (!playing && have >= wanted) playing = true;
    int step = ONE + ((int)have - (int)wanted) * 8;                                 // Up to 1% or so
    if (step > ONE * 101 / 100) step = ONE * 101 / 100;
    if (step < ONE * 99 / 100) step = ONE * 99 / 100;
    static int16_t last[2];
    for (int i = 0;i < frames;i++) {
        if (have < 2 && playing) { playing = false;fsndBreaks++; }
        if (playing) {
            const int16_t *a = samples + (taken % QUEUE) * 2,*b = samples + ((taken + 1) % QUEUE) * 2;
            for (int c = 0;c < 2;c++) last[c] = a[c] + (((b[c] - a[c]) * (int)(position >> 1)) >> 15);
            position += step;
            const int move = position >> 16;
            position &= 0xFFFF;have -= move;
            __atomic_store_n(&taken,taken + move,__ATOMIC_RELEASE);
        }
        *stereo++ = last[0];*stereo++ = last[1];
    }
}
