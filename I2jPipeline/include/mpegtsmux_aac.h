/* mpegtsmux_aac.h -- mpegtsmux AAC ADTS preparation
 * One helper used by the TWC fork of the GStreamer MPEG-TS muxer
 * (struct TwcMpegTsMux, per-pad MpegTsPadData) to wrap raw AAC access units with
 * a 7-byte ADTS header before packetization.
 *
 * Input codec_data is the 2-byte MPEG-4 AudioSpecificConfig as decoded by the
 * code (field names per DWARF):
 *     byte0 bits 3..2, +1          -> obj_type   (logged "object type")
 *     byte0 bits 1..0 | byte1 bit7 -> rate_idx   (logged "Rate index")
 *     byte1 bits 6..3              -> channels   (logged "channels")
 *
 * ADTS header emitted (7 bytes): 0xFF, 0xF1 (=-15), then obj_type / rate_idx /
 * channels bitfields and the frame length (= payload + 7) split across bytes 3..5,
 * buffer fullness 0x7FF, and 0xFC in byte 6.
 *
 * The gst_buffer_copy_into()/gst_buffer_fill() calls appear argument-less in the
 * Hex-Rays output (the 32-bit decompiler could not type the varargs-adjacent
 * prototypes); the data flow is unambiguous: a freshly allocated out_size buffer
 * receives the 7 header bytes followed by the original payload copy.
 *
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/mpegtsmux/mpegtsmux_aac.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */
#include "mpegtsmux.h"        /* as upstream mpegtsmux_aac.h:86 */

/* ---- public API (DWARF decl lines in comments) ---- */

extern GstBuffer * mpegtsmux_prepare_aac(GstBuffer * buf, MpegTsPadData * data, TwcMpegTsMux * mux);  /* ../I2jGstLib/mpegtsmux/mpegtsmux_aac.c:93 */
