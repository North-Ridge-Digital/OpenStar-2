# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcVideoMixerBlend.c  (GROUP 3)

FILE = "TwcVideoMixerBlend.c"
CU = "../I2jGstLib/TwcVideoMixerBlend.c"

SRC_HEADER = r"""/* ===========================================================================
 * TwcVideoMixerBlend.c -- SSE2 pixel blend/fill kernels for the video mixer
 *
 * Purpose in the pipeline
 * -----------------------
 * Pixel-level building blocks used by TwcVideoMixer when it composites the
 * weather/graphics layer over live video: a solid-color frame fill and a
 * per-pixel alpha blend of a source frame into a destination frame at an
 * (x,y) offset with a global alpha.  TwcVideoMixerBlend_GetFunctions is the
 * dispatch that hands the mixer its four kernel pointers per video format.
 *
 * Key data structures
 * -------------------
 * - BlendFunction     (../I2jGstLib/TwcVideoMixerBlend.h:26)
 *     void (*)(GstVideoFrame *src, gint x, gint y, gdouble src_alpha,
 *              GstVideoFrame *dest)
 * - FillCheckerFunction (../I2jGstLib/TwcVideoMixerBlend.h:27)
 * - FillColorFunction (see the GetFunctions signature)
 * Only GST_VIDEO_FORMAT_AYUV is supported: all four kernels operate on packed
 * 8-bit AYUV (4 bytes/pixel), 4 pixels per SSE2 iteration.
 *
 * GStreamer hooks: none directly (no element/pads/properties); consumes
 * GstVideoFrame from gst/video/video.h.
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcVideoMixerBlend.c  Funcs: 4 @ 0x00453284..0x004536a2
 * Each function keeps address + original source line + DWARF DIE locator.
 * DWARF additionally lists blendsse (c:110), video_mixer_blend_ayuv (c:208)
 * and _blend_loop_ayuv (c:231) -- earlier scalar versions of these kernels --
 * without bodies in this CU's export (INFERRED: superseded/unreferenced at
 * final link).
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcVideoMixerBlend.h"',
    "#include <emmintrin.h>",
    "#include <glib.h>",
    "#include <gst/video/video.h>",
]

SRC_PRELUDE = r"""/* IDA rotate intrinsics used in the AYUV word packing of fill_color_argb. */
#ifndef __ROL2__
#define __ROL2__(x, n) ((((guint16)(x)) << (n)) | (((guint16)(x)) >> (16 - (n))))
#define __ROL4__(x, n) ((((guint32)(x)) << (n)) | (((guint32)(x)) >> (32 - (n))))
#endif

/* 16-byte .rodata constants referenced by blend_ayuv (values are NOT in the
 * function export; INFERRED below from the surrounding SSE2 arithmetic). */
extern const __m128i xmmword_4A1BD0;  /* INFERRED: 0x0100 in each epi16 lane (the 256 alpha scale) */
extern const __m128i xmmword_4A1BE0;  /* INFERRED: 128 per epi32 lane (rounding bias for >>8) */
extern const __m128i xmmword_4A1BF0;  /* INFERRED: 0xFF000000 per epi32 lane (force A=255 in AYUV) */"""

H_INTRO = r"""/* ===========================================================================
 * TwcVideoMixerBlend.h -- reconstructed interface of
 * ../I2jGstLib/TwcVideoMixerBlend.c
 *
 * Video-mixer pixel kernels (solid fill / alpha blend) plus the per-format
 * dispatch TwcVideoMixerBlend_GetFunctions.  Only GST_VIDEO_FORMAT_AYUV is
 * implemented.  Function-pointer typedefs are the DWARF originals
 * (TwcVideoMixerBlend.h:26-27).
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <glib.h>",
    "#include <gst/video/video.h>",
]

SUMMARIES = {
    "dummy_FillCheckerFunction":
        "No-op checkerboard fill (checker pattern unused for AYUV).",
    "fill_color_argb":
        "Fill a frame with one solid color: pack Y/U/V into one 32-bit AYUV "
        "word, replicate it across a scratch scanline (scalar head, SSE2 "
        "middle, scalar tail), then memcpy the row down the whole frame.",
    "blend_ayuv":
        "SSE2 alpha blend of the AYUV source frame into dest at (xpos,ypos) "
        "with global src_alpha in 8.8 fixed point (256 = opaque); clips the "
        "source against the dest bounds and processes 4 pixels per iteration.",
    "TwcVideoMixerBlend_GetFunctions":
        "Format dispatch: for GST_VIDEO_FORMAT_AYUV hand back blend_ayuv for "
        "both blend and overlay, dummy_FillCheckerFunction and "
        "fill_color_argb; every other format is unsupported (returns FALSE).",
}

EDITS = [
    # -- fill_color_argb: the g_malloc scratch row is a pixel row, not a TwcPrcMgr --
    ("""  TwcPrcMgr *v8; // eax
  unsigned int v9; // ecx""",
     """  guint32 *row;    /* was v8: g_malloc() scratch scanline (Hex-Rays mis-typed it TwcPrcMgr) */
  unsigned int v9; // ecx"""),
    ("""  v8 = (TwcPrcMgr *)g_malloc(v15);""",
     """  row = (guint32 *)g_malloc(v15);   /* one scanline of AYUV dwords */"""),
    ("""      *((_DWORD *)&v8->pipeline + v10++) = v7;
    while ( v9 > v10 );""",
     """      row[v10++] = v7;
    while ( v9 > v10 );"""),
    ("""      v12 = (__m128i *)(&v8->pipeline + v9);""",
     """      v12 = (__m128i *)(row + v9);"""),
    ("""          *((_DWORD *)&v8->pipeline + v10++) = v7;
        while ( v5 > (int)v10 );""",
     """          row[v10++] = v7;
        while ( v5 > (int)v10 );"""),
    ("""      qmemcpy(v4, v8, v15);""",
     """      memcpy(v4, row, v15);"""),
    ("""  g_free(v8);
}""",
     """  g_free(row);
}"""),
    # -- fill_color_argb: AYUV packing explanation --
    ("""  v6 = V | (U << 8) | (Y << 16) | 0xFF000000;
  LOWORD(v6) = __ROL2__(V | ((_WORD)U << 8), 8);
  v7 = __ROL4__(v6, 16);
  LOWORD(v7) = __ROL2__(v7, 8);""",
     """  /* pack one AYUV dword (byte order A,Y,U,V little-endian); the rotates
   * shuffle V|U<<8 into the U,V byte pair. */
  v6 = V | (U << 8) | (Y << 16) | 0xFF000000;
  LOWORD(v6) = __ROL2__(V | ((_WORD)U << 8), 8);
  v7 = __ROL4__(v6, 16);
  LOWORD(v7) = __ROL2__(v7, 8);"""),

    # -- blend_ayuv: alpha fixed point + main loop notes --
    ("""  v37 = (int)(256.0 * src_alpha);""",
     """  v37 = (int)(256.0 * src_alpha);   /* global alpha as 8.8 fixed point (256 = opaque) */"""),
    ("""        for ( i = 0; i < width; i += 4 )
        {""",
     """        for ( i = 0; i < width; i += 4 )   /* 4 AYUV pixels per SSE2 iteration */
        {"""),
]
