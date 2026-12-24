/* shim: syntax-gate only. Real header: winnt.h (Hex-Rays byte helpers) (external SDK). */
#pragma once
#include "dwarf_prelude.h"
#include "dwarf_funcs.h"
#include "dwarf_globals.h"

/* Hex-Rays/MinGW byte-extraction helpers used verbatim by the decompilation.
 * Definitions match MinGW <winnt.h>; LODWORD/HIDWORD are Hex-Rays pseudo-ops
 * for the two 32-bit halves of a 64-bit slot (x86 little-endian). */
#ifndef LOBYTE
#define LOBYTE(a)  ((unsigned char)((a) & 0xff))
#define BYTE1(a)   ((unsigned char)(((a) >> 8) & 0xff))
#define BYTE2(a)   ((unsigned char)(((a) >> 16) & 0xff))
#define HIBYTE(a)  ((unsigned char)(((a) >> 24) & 0xff))
#define LOWORD(a)  ((unsigned short)((a) & 0xffff))
#define HIWORD(a)  ((unsigned short)(((a) >> 16) & 0xffff))
#define LODWORD(a) (((unsigned int *)&(a))[0])
#define HIDWORD(a) (((unsigned int *)&(a))[1])
#endif
