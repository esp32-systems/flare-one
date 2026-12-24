// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      wd1770_module.h
//      Purpose :   The WD1770 disk controller, and two drives.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

#define FDC_DRIVES      (2)

void FDCReset(void);                                                                // The controller. The disks stay in.
bool FDCInsert(int drive,const char *name);                                         // A file on the storage. "" takes it out
const char *FDCWhere(int drive);                                                    // Its name, "" for none
void FDCSelect(int drive,int side);                                                 // -1 for no drive
bool FDCIsReady(void);                                                              // There is a disk in the one selected
uint8_t FDCRead(int port);                                                          // 0 status, 1 track, 2 sector, 3 data
void FDCWrite(int port,uint8_t data);
void FDCUpdate(void);                                                               // Each frame : saves what was written, after a while
void FDCFlush(void);                                                                // Save it now
