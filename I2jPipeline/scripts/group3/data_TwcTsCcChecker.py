# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcTsCcChecker.c  (GROUP 3)

FILE = "TwcTsCcChecker.c"
CU = "../I2jGstLib/TwcTsCcChecker.c"

SRC_HEADER = r"""/* ===========================================================================
 * TwcTsCcChecker.c -- MPEG-2 TS continuity-counter (CC) checker
 *
 * Purpose in the pipeline
 * -----------------------
 * Passive per-PID transport-stream continuity statistics for the TS ingest
 * path (TwcTsSrc feeds every 188-byte TS packet's PID through the CC check).
 * For each of the 8192 PIDs it remembers the last CC value seen and counts
 * both packets and CC errors, so operators can dump a discontinuity report
 * (telnet/debug console: TwcTsCcChecker_Print).
 *
 * Key data structures
 * -------------------
 * - TwcTsCcChecker (../I2jGstLib/TwcTsCcChecker.h:9, size 73732): three
 *   parallel per-PID arrays -- cc_last[0x2000] (last CC, 0xFF = never seen),
 *   cc_errs[0x2000] (discontinuity count) and ts_pkts[0x2000] (packet count).
 *   TwcTsCcChecker_Print walks cc_errs[] and reaches ts_pkts[] through
 *   cc_errs[0x2000] (the arrays are adjacent; raw pointer walk kept below).
 *
 * GStreamer hooks: none (plain utility object, no element/pads/properties).
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcTsCcChecker.c   Funcs: 3 @ 0x0043e524 .. 0x0043e5df
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcTsCcChecker.h"',
    "#include <string.h>",
    "#include <glib.h>",
]

H_INTRO = r"""/* ===========================================================================
 * TwcTsCcChecker.h -- reconstructed interface of ../I2jGstLib/TwcTsCcChecker.c
 *
 * Per-PID MPEG-2 TS continuity-counter statistics (8192 PIDs).  DWARF type
 * reconstructed from .debug_info (original header ../I2jGstLib/TwcTsCcChecker.h
 * was not recovered); member offsets are marked +off where non-obvious.
 * ===========================================================================*/"""

H_INCLUDES = ["#include <glib.h>"]

SUMMARIES = {
    "TwcTsCcChecker_Init":
        "Zero the whole checker and mark every PID's last CC as 'unseen' "
        "(0xFF); PID 0x1FFF is preset to 0.",
    "TwcTsCcChecker_Print":
        "Dump 'PID, ts_pkts, CC Errs' for every PID that carried packets "
        "(cc_last != -1); ts_pkts[] is reached via the adjacent cc_errs[0x2000] "
        "slot.",
    "TwcTsCcChecker_Reset":
        "Optionally clear the per-PID error counts (rstErrs) and/or the "
        "per-PID packet counts (rstCnts).",
}

EDITS = [
    ("""  memset(self, 0, sizeof(TwcTsCcChecker));
  memset(self->cc_last, 255, sizeof(self->cc_last));
  self->cc_last[0x1FFF] = 0;""",
     """  memset(self, 0, sizeof(TwcTsCcChecker));
  /* 0xFF == 'no CC seen yet for this PID' (Print tests cc_last[i] != -1). */
  memset(self->cc_last, 255, sizeof(self->cc_last));
  self->cc_last[0x1FFF] = 0;   /* PID 0x1FFF (null packets) starts at CC 0 */"""),
]
