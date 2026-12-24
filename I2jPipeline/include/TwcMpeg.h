/* TwcMpeg.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcMpeg.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * MPEG/VBI data types shared across I2jGstLib: closed-caption triplets and VITC
 * time codes as recovered from MPEG-2 user_data / H.264 SEI payloads
 * (ATSC A/53 "GA94" user data + a TWC-private trailing time-code block).
 * These types feed the TwcCcQueue (caption distribution) and the timekeeper
 * (see TwcPtsAndVitc).
 *
 * Struct/enum layouts verbatim from DWARF (decl_file:decl_line per member).
 */
#ifndef TWC_MPEG_H
#define TWC_MPEG_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif

/* CCData_t -- ../I2jGstLib/TwcMpeg.h:14 (struct CCData_s, size 3).
 * One closed-caption packet as carried in A/53 cc_data_pkt: 1-byte
 * valid/type/rsvd bit header + 2 payload bytes. */

/* VITCData_t -- 4-byte packed vertical-interval time code 0xHHMMSSTT
 * (byte 3 = hour, byte 2 = minute, byte 1 = second, byte 0 = frame), as stored
 * in VBIData_t.vitc[] and TwcPtsAndVitc.vitc (DWARF typedef, TIL ordinal 319;
 * sized from TwcMpeg.h:38 usage). */

/* VBIData_t -- ../I2jGstLib/TwcMpeg.h:25 (size 116).
 * Accumulated per-frame VBI data parsed out of user data / SEI. */

/* TwcPtsAndVitc -- ../I2jGstLib/TwcMpeg.h:38 (size 16).
 * Latest {PTS, VITC} snapshot of the stream (queried via
 * TwcMpegUserData_GetPtsAndVitc / TwcH264Sei_GetPtsAndVitc). */

/* Return/flag bits of TwcMpegParseUserData -- ../I2jGstLib/TwcMpeg.h:49. */
#ifndef TWCTYPE_TwcMpegParseUserDataFlags_DEFINED
#define TWCTYPE_TwcMpegParseUserDataFlags_DEFINED
typedef enum _twcanon_2cf93 TwcMpegParseUserDataFlags;
#endif /* TWCTYPE_TwcMpegParseUserDataFlags_DEFINED */

/* ../I2jGstLib/TwcMpeg.c:157 (ea=0x409fb0).
 * Parse one A/53 (+TWC VITC extension) user_data payload into *vbi.
 * procFlags bit0: payload starts AT the user_data_type_code (the "GA94"
 * identifier has already been consumed by the caller). */
int TwcMpegParseUserData(VBIData_t *vbi, unsigned char *ud, int procFlags);

#ifdef __cplusplus
}
#endif
#endif /* TWC_MPEG_H */
