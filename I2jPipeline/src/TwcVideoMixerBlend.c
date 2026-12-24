/* ===========================================================================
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
 * ===========================================================================*/

#include "TwcVideoMixerBlend.h"
#include <emmintrin.h>
#include <glib.h>
#include <gst/video/video.h>

/* IDA rotate intrinsics used in the AYUV word packing of fill_color_argb. */
#ifndef __ROL2__
#define __ROL2__(x, n) ((((guint16)(x)) << (n)) | (((guint16)(x)) >> (16 - (n))))
#define __ROL4__(x, n) ((((guint32)(x)) << (n)) | (((guint32)(x)) >> (32 - (n))))
#endif

/* blend_ayuv's 16-byte constants are compiler-materialised _mm_set1 values;
 * read from .rdata: 0x4a1bd0 = 0x00ff per epi16 lane (255 - alpha),
 * 0x4a1be0 = 0x80 per epi32 lane (rounding before >>8),
 * 0x4a1bf0 = 0x000000ff per epi32 lane (A byte = 255 in AYUV). */

/* dummy_FillCheckerFunction @ 0x453284   [0x00453284 .. 0x00453285]
 *   orig ../I2jGstLib/TwcVideoMixerBlend.c:1246   DWARF .debug_info+0x14388c
 *   No-op checkerboard fill (checker pattern unused for AYUV).
 */
void __cdecl dummy_FillCheckerFunction(GstVideoFrame *frame)
{
  ;
}

/* fill_color_argb @ 0x453288   [0x00453288 .. 0x004533ad]
 *   orig ../I2jGstLib/TwcVideoMixerBlend.c:312   DWARF .debug_info+0x1438ce
 *   Fill a frame with one solid color: pack Y/U/V into one 32-bit AYUV word,
 *     replicate it across a scratch scanline (scalar head, SSE2 middle, scalar
 *     tail), then memcpy the row down the whole frame.
 */
void __cdecl fill_color_argb(GstVideoFrame *frame, gint Y, gint U, gint V)
{
  char *v4;
  int v5;
  unsigned int v6;
  unsigned int v7;
  guint32 *row;    /* was v8: g_malloc() scratch scanline (Hex-Rays mis-typed it TwcPrcMgr) */
  unsigned int v9;
  unsigned int v10;
  __m128i v11;
  __m128i *v12;
  unsigned int v13;
  int v14;
  unsigned int v15;
  gint height;
  unsigned int v17;
  unsigned int v18;
  int v19;

  v4 = (char *)frame->data[0];
  v5 = -(-frame->info.width >> frame->info.finfo->w_sub[0]);
  height = -(-frame->info.height >> frame->info.finfo->h_sub[0]);
  /* pack one AYUV dword (byte order A,Y,U,V little-endian); the rotates
   * shuffle V|U<<8 into the U,V byte pair. */
  v6 = V | (U << 8) | (Y << 16) | 0xFF000000;
  v6 = (v6 & 0xFFFF0000u) | (guint16)__ROL2__(V | ((guint16)U << 8), 8);
  v7 = __ROL4__(v6, 16);
  v7 = (v7 & 0xFFFF0000u) | (guint16)__ROL2__(v7, 8);   /* = A,Y,U,V bytes */
  v15 = -4 * (-frame->info.width >> frame->info.finfo->w_sub[0]);
  row = (guint32 *)g_malloc(v15);   /* one scanline of AYUV dwords */
  if ( v5 > 0 )
  {
    v9 = -((guint8)((guint8)(guintptr)row & 0xF) >> 2) & 3;
    if ( v5 <= v9 )
      v9 = v5;
    if ( (unsigned int)v5 <= 6 )
      v9 = v5;
    v10 = 0;
    if ( v9 == 0 )
      goto LABEL_19;
    do
      row[v10++] = v7;
    while ( v9 > v10 );
    if ( v5 != v9 )
    {
LABEL_19:
      v18 = v5 - v9;
      v17 = (v5 - v9) >> 2;
      v19 = 4 * v17;
      if ( 4 * v17 == 0 )
        goto LABEL_20;
      v11 = _mm_shuffle_epi32(_mm_cvtsi32_si128(v7), 0);
      v12 = (__m128i *)(row + v9);
      v13 = 0;
      do
      {
        *v12 = v11;
        ++v13;
        ++v12;
      }
      while ( v13 < v17 );
      v10 += v19;
      if ( v18 != v19 )
      {
LABEL_20:
        do
          row[v10++] = v7;
        while ( v5 > (int)v10 );
      }
    }
  }
  v14 = 0;
  if ( height > 0 )
  {
    do
    {
      memcpy(v4, row, v15);
      v4 += v15;
      ++v14;
    }
    while ( v14 != height );
  }
  g_free(row);
}

/* blend_ayuv @ 0x4533b0   [0x004533b0 .. 0x00453667]
 *   orig ../I2jGstLib/TwcVideoMixerBlend.c:233   DWARF .debug_info+0x143b0f
 *   SSE2 alpha blend of the AYUV source frame into dest at (xpos,ypos) with
 *     global src_alpha in 8.8 fixed point (256 = opaque); clips the source
 *     against the dest bounds and processes 4 pixels per iteration.
 */
void __cdecl blend_ayuv(GstVideoFrame *srcframe, gint xpos, gint ypos, gdouble src_alpha, GstVideoFrame *destframe)
{
  gint width;
  const __m128i *v6;
  gint v7;
  int v8;
  int v9;
  gint v10;
  int v11;
  __m128i *v12;
  int v13;
  __m128i *v14;
  const __m128i *v15;
  gint i;
  __m128i v17;
  __m128i v18;
  __m128i v19;
  __m128i v20;
  __m128i v21;
  __m128i v22;
  __m128i v23;
  __m128i v24;
  __m128i v25;
  __m128i v26;
  __m128i v27;
  __m128i v28;
  __m128i v29;
  __m128i v30;
  __m128i v31;
  signed int v32;
  gint src_height;
  int v34;
  int v35;
  int v36;
  int v37;

  width = srcframe->info.width;
  src_height = srcframe->info.height;
  v6 = (const __m128i *)srcframe->data[0];
  v32 = srcframe->info.stride[srcframe->info.finfo->plane[0]];
  v34 = (int)destframe->data[0];
  v7 = destframe->info.stride[destframe->info.finfo->plane[0]];
  v8 = -(-destframe->info.width >> destframe->info.finfo->w_sub[0]);
  v9 = -(-destframe->info.height >> destframe->info.finfo->h_sub[0]);
  v37 = (int)(256.0 * src_alpha);   /* global alpha as 8.8 fixed point (256 = opaque) */
  if ( v37 <= 0 )
    return;
  if ( xpos < 0 )
  {
    v6 = (const __m128i *)((char *)v6 - 4 * xpos);
    width += xpos;
    v36 = 0;
    xpos = 0;
    v10 = ypos;
    if ( ypos >= 0 )
      goto LABEL_5;
LABEL_19:
    v6 = (const __m128i *)((char *)v6 - v32 * v10);
    src_height += ypos;
    v35 = 0;
    ypos = 0;
    goto LABEL_6;
  }
  v36 = 4 * xpos;
  v10 = ypos;
  if ( ypos < 0 )
    goto LABEL_19;
LABEL_5:
  v35 = v7 * v10;
LABEL_6:
  if ( v8 < width + xpos )
    width = v8 - xpos;
  v11 = v9 - ypos;
  if ( v9 >= src_height + ypos )
    v11 = src_height;
  src_height = v11;
  v12 = (__m128i *)(v34 + v36 + v35);
  if ( v11 > 0 )
  {
    v34 = 16 * (width / -4 + v32 / 16);
    v35 = 16 * (width / -4 + v7 / 16);
    v32 = 16 * (((unsigned int)(width - 1) >> 2) + 1);
    v13 = 0;
    do
    {
      if ( width > 0 )
      {
        v14 = v12;
        v15 = v6;
        for ( i = 0; i < width; i += 4 )   /* 4 AYUV pixels per SSE2 iteration */
        {
          v17 = _mm_loadu_si128(v15);
          v18 = _mm_loadu_si128(v14);
          ++v15;
          v19 = _mm_unpacklo_epi8(v17, _mm_setzero_si128());
          v20 = _mm_unpackhi_epi8(v17, _mm_setzero_si128());
          v21 = _mm_unpacklo_epi8(v18, _mm_setzero_si128());
          v31 = _mm_unpackhi_epi8(v18, _mm_setzero_si128());
          v22 = _mm_shufflehi_epi16(_mm_shufflelo_epi16(v19, 0), 0);
          v23 = _mm_shufflehi_epi16(_mm_shufflelo_epi16(v20, 0), 0);
          v24 = _mm_sub_epi16(_mm_set1_epi16(0x00ff), v22);
          v25 = _mm_sub_epi16(_mm_set1_epi16(0x00ff), v23);
          v26 = _mm_unpacklo_epi16(v22, v24);
          v27 = _mm_unpackhi_epi16(v22, v24);
          v28 = _mm_unpacklo_epi16(v23, v25);
          v30 = _mm_unpackhi_epi16(v23, v25);
          v29 = _mm_load_si128(&v31);
          *v14++ = _mm_or_si128(
                     _mm_packus_epi16(
                       _mm_packs_epi32(
                         _mm_srai_epi32(
                           _mm_add_epi32(_mm_madd_epi16(_mm_unpacklo_epi16(v19, v21), v26), _mm_set1_epi32(0x80)),
                           8u),
                         _mm_srai_epi32(
                           _mm_add_epi32(_mm_madd_epi16(_mm_unpackhi_epi16(v19, v21), v27), _mm_set1_epi32(0x80)),
                           8u)),
                       _mm_packs_epi32(
                         _mm_srai_epi32(
                           _mm_add_epi32(_mm_madd_epi16(_mm_unpacklo_epi16(v20, v29), v28), _mm_set1_epi32(0x80)),
                           8u),
                         _mm_srai_epi32(
                           _mm_add_epi32(_mm_madd_epi16(_mm_unpackhi_epi16(v20, v29), v30), _mm_set1_epi32(0x80)),
                           8u))),
                     _mm_set1_epi32(0xff));
        }
        v6 = (const __m128i *)((char *)v6 + v32);
        v12 = (__m128i *)((char *)v12 + v32);
      }
      ++v13;
      v6 = (const __m128i *)((char *)v6 + v34);
      v12 = (__m128i *)((char *)v12 + v35);
    }
    while ( v13 != src_height );
  }
}

/* TwcVideoMixerBlend_GetFunctions @ 0x453668   [0x00453668 .. 0x004536a2]
 *   orig ../I2jGstLib/TwcVideoMixerBlend.c:1251   DWARF .debug_info+0x1442f2
 *   Format dispatch: for GST_VIDEO_FORMAT_AYUV hand back blend_ayuv for both
 *     blend and overlay, dummy_FillCheckerFunction and fill_color_argb; every
 *     other format is unsupported (returns FALSE).
 */
gboolean __cdecl TwcVideoMixerBlend_GetFunctions(
        GstVideoFormat fmt,
        BlendFunction *blend,
        BlendFunction *overlay,
        FillCheckerFunction *fill_checker,
        FillColorFunction *fill_color)
{
  if ( fmt != GST_VIDEO_FORMAT_AYUV )
    return 0;
  *blend = blend_ayuv;
  *overlay = blend_ayuv;
  *fill_checker = dummy_FillCheckerFunction;
  *fill_color = fill_color_argb;
  return 1;
}
