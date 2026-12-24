/* SYNTAX-GATE STUB -- PROVISIONAL.  Owner: the refine group of
 * ../I2jPipeline/I2JPipeline.c.  DWARF-derived declarations for syntax
 * checking only; canonical file: include/I2JPipeline.h (wins once present).
 * PARTIAL: only the members touched by src/I2jHealthMon.c are listed (the
 * full DWARF struct ../I2jPipeline/I2JPipeline.h:163 is 8176 bytes with
 * ~200 configuration fields). */
#ifndef STUB_I2JPIPELINE_H
#define STUB_I2JPIPELINE_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcPcr.h"
#include "TwcVizGst.h"

/* ../I2jGstLib/TwcPadMonitor.h -- pad buffer counter (->buffers used). */
typedef struct {
    int buffers;
    unsigned char opaque[28];
} TwcPadMonitor;

/* ../I2jGstLib/TwcCirrusOutMgr.h -- Cirrus head-end output manager; the
 * health monitor reads five counters out of its card_sink record (slots
 * 128..132 of the int view). */
typedef struct {
    void * card_sink;
    unsigned char opaque[28];
} TwcCirrusOutMgr;

/* ../I2jPipeline/I2JPipeline.h:33 .. :163 (size 8176) -- the application. */
typedef struct {
    /* +0.. : argc/argv, ~200 config fields (see canonical header) */
    unsigned char head[392];        /* configuration block */
    unsigned int healthMask;        /* +392 */
    unsigned char mid[64];
    void * curClock;                /* GstClock *curClock -- stream clock */
    struct { int * ptr[9]; } stats; /* pipeline stat counters (ptr[1..8]) */
    TwcPadMonitor * padMonitors[12];
    TwcVizGstClient vizGstClient;
    TwcCirrusOutMgr * cirrus_out_mgr;
    TwcPcr twcPcr;
    GstElement * enc_out_udp_sink;  /* "lates2" property read here */
} I2JPipeline;

#endif
