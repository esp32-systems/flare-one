// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      slow.c
//      Purpose :   The blitter again, without its quick routines, to compare.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#define BLITTER_SLOW
#define blt             slowBlt
#define BLTReset        SlowReset
#define BLTSetProgram   SlowSetProgram
#define BLTCommand      SlowCommand
#define BLTExecute      SlowExecute
#include "../src/flareblit.c"
