/* ===========================================================================
 * TwcDpiScte35.h - SCTE 35 DPI (digital program insertion) splice_info_section
 *              parser/formatter (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib).
 *              Reconstructed from DWARF of I2JPipeline.exe (PE32 i386
 *              MinGW/GCC 4.7.0, DWARF v2).
 *
 * TwcDpiScte35SpliceInfo is the decoded form of a splice_info_section
 * (table_id 0xFC): the 33-bit pts_adjustment, the splice_command_type byte
 * and a union of per-command bodies (only splice_insert carries a real body
 * in this implementation; the others are 1-byte placeholders).
 *
 * Wire-format structs used by the parser/formatter (scte35_splice_info_section_hdr,
 * scte35_splice_insert_hdr, scte35_splice_time, scte35_break_duration,
 * scte35_splice_insert_trailer, scte35_splice_info_section_trailer) were
 * file-local in the original .c and are reconstructed in src/TwcDpiScte35.c.
 *
 * Traceability
 * ------------
 * Types   : DWARF _twcanon_36517 TwcDpiScte35SpliceInfo (TwcDpiScte35.h:33),
 *           union _twcanon_36477 (:38), member structs (:41..:83),
 *           TwcDpiHeader _twcanon_3618e (:9) -
 *           include_raw/hd/types_twc.h:2702-2760
 * Original: ../I2jGstLib/TwcDpiScte35.c / TwcDpiScte35.h
 * INFERRED: struct tags ("TwcDpiScte35SpliceInfo_s" etc. - originals were
 *           anonymous); the union is anonymous (the code addresses
 *           self->cmd_splice_insert directly).
 * ========================================================================= */

#ifndef TWCDPISCTE35_H
#define TWCDPISCTE35_H

#include <glib.h>  /* GLib-2.0: gint64/guint8/guint16/guint32/guint64/gboolean */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* DWARF: ../I2jGstLib/TwcDpiScte35.h:9  (size 16) */

/* --- per-command bodies (union members, 56 bytes dominated by splice_insert)
 * DWARF: TwcDpiScte35.h:41 / :47 / :53 / :71 / :77 / :83 ------------------- */

/* DWARF: ../I2jGstLib/TwcDpiScte35.h:41  (size 1)  - placeholder body */
#ifndef TWCTYPE_nu1_DEFINED
#define TWCTYPE_nu1_DEFINED
typedef struct TwcDpiCmdNull_s        { guint8 nu1; } TwcDpiCmdNull;
#endif /* TWCTYPE_nu1_DEFINED */
/* DWARF: ../I2jGstLib/TwcDpiScte35.h:47  (size 1)  - placeholder body */
#ifndef TWCTYPE_nu1_DEFINED
#define TWCTYPE_nu1_DEFINED
typedef struct TwcDpiCmdSched_s       { guint8 nu1; } TwcDpiCmdSched;
#endif /* TWCTYPE_nu1_DEFINED */
/* DWARF: ../I2jGstLib/TwcDpiScte35.h:71  (size 1)  - placeholder body */
#ifndef TWCTYPE_nu1_DEFINED
#define TWCTYPE_nu1_DEFINED
typedef struct TwcDpiCmdTimeSig_s     { guint8 nu1; } TwcDpiCmdTimeSig;
#endif /* TWCTYPE_nu1_DEFINED */
/* DWARF: ../I2jGstLib/TwcDpiScte35.h:77  (size 1)  - placeholder body */
#ifndef TWCTYPE_nu1_DEFINED
#define TWCTYPE_nu1_DEFINED
typedef struct TwcDpiCmdBandwidth_s   { guint8 nu1; } TwcDpiCmdBandwidth;
#endif /* TWCTYPE_nu1_DEFINED */
/* DWARF: ../I2jGstLib/TwcDpiScte35.h:83  (size 1)  - placeholder body
 * (used by the decompiler as a byte-granular pun for the whole union) */
#ifndef TWCTYPE_nu1_DEFINED
#define TWCTYPE_nu1_DEFINED
typedef struct TwcDpiCmdPrivate_s     { guint8 nu1; } TwcDpiCmdPrivate;
#endif /* TWCTYPE_nu1_DEFINED */

/* DWARF: ../I2jGstLib/TwcDpiScte35.h:53  (size 56) - splice_insert body */
#ifndef TWCTYPE_TwcDpiCmdSpliceInsert_DEFINED
#define TWCTYPE_TwcDpiCmdSpliceInsert_DEFINED
typedef struct TwcDpiCmdSpliceInsert_s {
    guint32  splice_event_id;               /* +0  */
    gboolean splice_event_cancel_indicator; /* +4  */
    gboolean out_of_network_indicator;      /* +8  */
    gboolean program_splice_flag;           /* +12 */
    gboolean duration_flag;                 /* +16 */
    gboolean splice_immediate_flag;         /* +20 */
    guint64  pts;                           /* +24  33-bit splice time (0 => not specified) */
    gboolean auto_return;                   /* +32 break_duration.auto_return */
    gint64   duration;                      /* +40 break_duration (33-bit)   */
    guint16  unique_program_id;             /* +48 */
    guint8   avail_num;                     /* +50 */
    guint8   avails_expected;               /* +51 */
} TwcDpiCmdSpliceInsert;
#endif /* TWCTYPE_TwcDpiCmdSpliceInsert_DEFINED */

/* DWARF: ../I2jGstLib/TwcDpiScte35.h:33  (size 72) */

/* splice_command_type values named by TwcDpiScte35_DumpSpliceInfo():
 *   0    "splice_null"
 *   4    "splice_schedule"
 *   5    "splice_insert"          (the only parsed/formed body)
 *   6    "time_signal"
 *   7    "bandwidth_reservation"
 *   0xFF "private_command"
 *   else "Reserved"
 */

/* ../I2jGstLib/TwcDpiScte35.h:96  ea=0x418364
 * Decode one splice_info_section (raw big-endian bytes) into *self.
 * Returns 0 = OK/cancelled, 1 = bad table_id, 2 = unsupported command. */
int TwcDpiScte35_ParseSpliceInfo(TwcDpiScte35SpliceInfo *self, guint8 *data);

/* ../I2jGstLib/TwcDpiScte35.h:99  ea=0x418590
 * Encode *self back into a splice_info_section (incl. MPEG CRC-32).
 * Returns the section length in bytes, or -1 for an unsupported command. */
int TwcDpiScte35_FormatSpliceInfo(TwcDpiScte35SpliceInfo *self, guint8 *data);

/* ../I2jGstLib/TwcDpiScte35.h:102  ea=0x4187e8
 * Human-readable dump of *self via g_printerr(). */
void TwcDpiScte35_DumpSpliceInfo(TwcDpiScte35SpliceInfo *self);

#endif /* TWCDPISCTE35_H */
