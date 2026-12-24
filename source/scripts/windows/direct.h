// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      direct.h
//      Purpose :   What the Flare One assembler wants from Windows, elsewhere.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      buildfl1.py builds the assembler with this directory, except on Windows. As well as getcwd(), the sources
//      name files in the wrong case and with \ ; and a file is read into memory and used as a string, with no
//      zero at its end.
//

#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <dirent.h>
#include <string>

static inline FILE *OpenAnyCase(const char *name,const char *mode) {
    std::string path(name),at;
    for (char &c : path) if (c == '\\') c = '/';
    FILE *f = fopen(path.c_str(),mode);
    if (f != NULL || mode[0] != 'r') return f;
    for (size_t p = 0;p <= path.size();) {                                          // Each part of it, as it is on the disk
        size_t end = path.find('/',p);
        if (end == std::string::npos) end = path.size();
        std::string part = path.substr(p,end - p);
        if (DIR *d = opendir(at.empty() ? "." : at.c_str())) {
            while (struct dirent *e = readdir(d)) if (strcasecmp(e->d_name,part.c_str()) == 0) { part = e->d_name;break; }
            closedir(d);
        }
        at += part;
        if (end < path.size()) at += '/';
        p = end + 1;
    }
    return fopen(at.c_str(),mode);
}

static inline void *AllocateWithZero(size_t size) { return calloc(1,size + 1); }

#define fopen   OpenAnyCase
#define malloc  AllocateWithZero
#define stricmp strcasecmp
