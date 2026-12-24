/* ===========================================================================
 * TwcDpiScte35.c - SCTE 35 DPI splice_info_section parse/format/dump
 *              (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib).
 * ---------------------------------------------------------------------------
 * Purpose in the pipeline
 *   Encodes/decodes SCTE 35 splice_info_section messages (table_id 0xFC) that
 *   drive DPI (digital program insertion) ad splices in the transport stream.
 *   TwcDpiScte35_ParseSpliceInfo() decodes the big-endian wire bytes into a
 *   TwcDpiScte35SpliceInfo (only the splice_insert command body is fully
 *   decoded), TwcDpiScte35_FormatSpliceInfo() writes one back including the
 *   4-byte MPEG CRC-32, and TwcDpiScte35_DumpSpliceInfo() prints a decode for
 *   the debug console.  Consumers: the TS program manager / mux path
 *   (TwcTsPgmMgr.c, mpegtsmux) and the DPI metadata capture
 *   (TwcA52MdCapture.c side of the pipeline).
 *
 * Key data structures
 *   TwcDpiScte35SpliceInfo  - decoded splice (include/TwcDpiScte35.h).
 *   scte35_* wire structs   - file-local in the original .c (decl lines
 *                             52..211), reconstructed below as documentation
 *                             of the on-wire bit layout; the decompiled code
 *                             addresses the same bytes via offsets and the
 *                             decoded struct, so these are not referenced by
 *                             the functions.
 *
 * GStreamer hooks
 *   None directly - plain C utility over raw section bytes.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcDpiScte35.c
 *               (DWARF v2 CU in I2JPipeline.exe, MinGW/GCC 4.7.0, base 0x400000)
 * Refined from: decomp_raw/hd/TwcDpiScte35.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <string.h> /* memset */
#include <stdlib.h> /* _byteswap_ulong/_byteswap_ushort (MinGW MSVC-compat) */
#include <glib.h>   /* g_printerr */
#include "TwcDpiScte35.h"

/* ---------------------------------------------------------------------------
 * Wire-format structs (original file-local; decl lines 52..211 of the original
 * ../I2jGstLib/TwcDpiScte35.c).  INFERRED: bitfield widths - DWARF records the
 * member order (LSB-first on i386 GCC) but not the widths; they follow from
 * the SCTE 35 wire layout and are confirmed byte-for-byte by the parse/format
 * code below.  Kept as documentation; the functions use offset access.
 * ------------------------------------------------------------------------ */

/* original: scte35_splice_info_section_hdr,  TwcDpiScte35.c:52  (size 14).
 * Local copy guarded by the umbrella's TWCTYPE macro (F1 dedupe). */
#ifndef TWCTYPE_scte35_splice_info_section_hdr_DEFINED
#define TWCTYPE_scte35_splice_info_section_hdr_DEFINED
typedef struct scte35_splice_info_section_hdr {
    unsigned char table_id;                /* +0  0xFC */
    unsigned char section_length_1   : 4;  /* +1  section_length bits 11..8 */
    unsigned char rsvd1              : 2;  /* +1  */
    unsigned char private_indicator  : 1;  /* +1  */
    unsigned char section_syntax_indicator : 1; /* +1 */
    unsigned char section_length_0;        /* +2  section_length bits 7..0 */
    unsigned char protocol_version;        /* +3  */
    unsigned char pts_adjustment_4    : 1; /* +4  PTS adjustment bit 32 */
    unsigned char encryption_algorithm: 6; /* +4  */
    unsigned char encrypted_packet    : 1; /* +4  */
    unsigned char pts_adjustment_3;        /* +5  PTS adj bits 31..24 */
    unsigned char pts_adjustment_2;        /* +6  */
    unsigned char pts_adjustment_1;        /* +7  */
    unsigned char pts_adjustment_0;        /* +8  bits 7..0 */
    unsigned char cw_index;                /* +9  */
    unsigned char rsvd3;                   /* +10 */
    unsigned char splice_command_length1 : 4; /* +11 cmd length bits 11..8 */
    unsigned char rsvd2                  : 4; /* +11 */
    unsigned char splice_command_length0;  /* +12 cmd length bits 7..0 */
    unsigned char splice_command_type;     /* +13 */
} scte35_splice_info_section_hdr;
#endif /* TWCTYPE_scte35_splice_info_section_hdr_DEFINED */

/* original: scte35_splice_info_section_trailer, TwcDpiScte35.c:76  (size 6) */
#ifndef TWCTYPE_scte35_splice_info_section_trailer_DEFINED
#define TWCTYPE_scte35_splice_info_section_trailer_DEFINED
typedef struct scte35_splice_info_section_trailer {
    unsigned char descriptor_loop_length[2]; /* +0 */
    unsigned char CRC_32[4];                 /* +2 MPEG CRC-32, big-endian */
} scte35_splice_info_section_trailer;
#endif /* TWCTYPE_scte35_splice_info_section_trailer_DEFINED */

/* original: scte35_splice_insert_hdr, TwcDpiScte35.c:153  (size 6) */
#ifndef TWCTYPE_scte35_splice_insert_hdr_DEFINED
#define TWCTYPE_scte35_splice_insert_hdr_DEFINED
typedef struct scte35_splice_insert_hdr {
    unsigned char splice_event_id[4];        /* +0 big-endian */
    unsigned char reserved1              : 7;/* +4 */
    unsigned char splice_event_cancel_indicator : 1; /* +4 */
    unsigned char reserved2              : 4;/* +5 */
    unsigned char splice_immediate_flag  : 1;/* +5 */
    unsigned char duration_flag          : 1;/* +5 */
    unsigned char program_splice_flag    : 1;/* +5 */
    unsigned char out_of_network_indicator:1;/* +5 */
} scte35_splice_insert_hdr;
#endif /* TWCTYPE_scte35_splice_insert_hdr_DEFINED */

/* original: scte35_splice_insert_trailer, TwcDpiScte35.c:166  (size 4) */
#ifndef TWCTYPE_scte35_splice_insert_trailer_DEFINED
#define TWCTYPE_scte35_splice_insert_trailer_DEFINED
typedef struct scte35_splice_insert_trailer {
    unsigned char unique_program_id[2]; /* +0 big-endian */
    unsigned char avail_num;            /* +2 */
    unsigned char avails_expected;      /* +3 */
} scte35_splice_insert_trailer;
#endif /* TWCTYPE_scte35_splice_insert_trailer_DEFINED */

/* original: scte35_splice_time, TwcDpiScte35.c:187  (size 5) */
#ifndef TWCTYPE_scte35_splice_time_DEFINED
#define TWCTYPE_scte35_splice_time_DEFINED
typedef struct scte35_splice_time {
    unsigned char pts1               : 1; /* +0  33-bit PTS bit 32 */
    unsigned char nu1                : 6; /* +0  reserved */
    unsigned char time_specified_flag: 1; /* +0  1 => 33-bit PTS follows */
    unsigned char pts0[4];                /* +1  PTS bits 31..0, big-endian */
} scte35_splice_time;
#endif /* TWCTYPE_scte35_splice_time_DEFINED */

/* original: scte35_break_duration, TwcDpiScte35.c:205  (size 5) */
#ifndef TWCTYPE_scte35_break_duration_DEFINED
#define TWCTYPE_scte35_break_duration_DEFINED
typedef struct scte35_break_duration {
    unsigned char duration1   : 1; /* +0  33-bit duration bit 32 */
    unsigned char reserved    : 6; /* +0  */
    unsigned char auto_return : 1; /* +0  */
    unsigned char duration0[4];    /* +1  duration bits 31..0, big-endian */
} scte35_break_duration;
#endif /* TWCTYPE_scte35_break_duration_DEFINED */

/* CRC-32 lookup table used by TwcDpiScte35_FormatSpliceInfo (MPEG-2 variant:
 * update crc = (crc << 8) ^ crc_tab[(crc >> 24) ^ *p], init 0xFFFFFFFF, no
 * final xor).  INFERRED declaration: the table itself lives in the binary's
 * .rdata (256 x 4 bytes); its contents are not part of this CU's
 * decompilation. */
/* crc_tab (DWARF decl_line 1, .rdata 0x493e80): the MPEG-2 CRC-32 table
 * (polynomial 0x04c11db7, MSB first), read from the exe. */
static const guint32 crc_tab[256] = {
  0x00000000, 0x04c11db7, 0x09823b6e, 0x0d4326d9, 0x130476dc, 0x17c56b6b,
  0x1a864db2, 0x1e475005, 0x2608edb8, 0x22c9f00f, 0x2f8ad6d6, 0x2b4bcb61,
  0x350c9b64, 0x31cd86d3, 0x3c8ea00a, 0x384fbdbd, 0x4c11db70, 0x48d0c6c7,
  0x4593e01e, 0x4152fda9, 0x5f15adac, 0x5bd4b01b, 0x569796c2, 0x52568b75,
  0x6a1936c8, 0x6ed82b7f, 0x639b0da6, 0x675a1011, 0x791d4014, 0x7ddc5da3,
  0x709f7b7a, 0x745e66cd, 0x9823b6e0, 0x9ce2ab57, 0x91a18d8e, 0x95609039,
  0x8b27c03c, 0x8fe6dd8b, 0x82a5fb52, 0x8664e6e5, 0xbe2b5b58, 0xbaea46ef,
  0xb7a96036, 0xb3687d81, 0xad2f2d84, 0xa9ee3033, 0xa4ad16ea, 0xa06c0b5d,
  0xd4326d90, 0xd0f37027, 0xddb056fe, 0xd9714b49, 0xc7361b4c, 0xc3f706fb,
  0xceb42022, 0xca753d95, 0xf23a8028, 0xf6fb9d9f, 0xfbb8bb46, 0xff79a6f1,
  0xe13ef6f4, 0xe5ffeb43, 0xe8bccd9a, 0xec7dd02d, 0x34867077, 0x30476dc0,
  0x3d044b19, 0x39c556ae, 0x278206ab, 0x23431b1c, 0x2e003dc5, 0x2ac12072,
  0x128e9dcf, 0x164f8078, 0x1b0ca6a1, 0x1fcdbb16, 0x018aeb13, 0x054bf6a4,
  0x0808d07d, 0x0cc9cdca, 0x7897ab07, 0x7c56b6b0, 0x71159069, 0x75d48dde,
  0x6b93dddb, 0x6f52c06c, 0x6211e6b5, 0x66d0fb02, 0x5e9f46bf, 0x5a5e5b08,
  0x571d7dd1, 0x53dc6066, 0x4d9b3063, 0x495a2dd4, 0x44190b0d, 0x40d816ba,
  0xaca5c697, 0xa864db20, 0xa527fdf9, 0xa1e6e04e, 0xbfa1b04b, 0xbb60adfc,
  0xb6238b25, 0xb2e29692, 0x8aad2b2f, 0x8e6c3698, 0x832f1041, 0x87ee0df6,
  0x99a95df3, 0x9d684044, 0x902b669d, 0x94ea7b2a, 0xe0b41de7, 0xe4750050,
  0xe9362689, 0xedf73b3e, 0xf3b06b3b, 0xf771768c, 0xfa325055, 0xfef34de2,
  0xc6bcf05f, 0xc27dede8, 0xcf3ecb31, 0xcbffd686, 0xd5b88683, 0xd1799b34,
  0xdc3abded, 0xd8fba05a, 0x690ce0ee, 0x6dcdfd59, 0x608edb80, 0x644fc637,
  0x7a089632, 0x7ec98b85, 0x738aad5c, 0x774bb0eb, 0x4f040d56, 0x4bc510e1,
  0x46863638, 0x42472b8f, 0x5c007b8a, 0x58c1663d, 0x558240e4, 0x51435d53,
  0x251d3b9e, 0x21dc2629, 0x2c9f00f0, 0x285e1d47, 0x36194d42, 0x32d850f5,
  0x3f9b762c, 0x3b5a6b9b, 0x0315d626, 0x07d4cb91, 0x0a97ed48, 0x0e56f0ff,
  0x1011a0fa, 0x14d0bd4d, 0x19939b94, 0x1d528623, 0xf12f560e, 0xf5ee4bb9,
  0xf8ad6d60, 0xfc6c70d7, 0xe22b20d2, 0xe6ea3d65, 0xeba91bbc, 0xef68060b,
  0xd727bbb6, 0xd3e6a601, 0xdea580d8, 0xda649d6f, 0xc423cd6a, 0xc0e2d0dd,
  0xcda1f604, 0xc960ebb3, 0xbd3e8d7e, 0xb9ff90c9, 0xb4bcb610, 0xb07daba7,
  0xae3afba2, 0xaafbe615, 0xa7b8c0cc, 0xa379dd7b, 0x9b3660c6, 0x9ff77d71,
  0x92b45ba8, 0x9675461f, 0x8832161a, 0x8cf30bad, 0x81b02d74, 0x857130c3,
  0x5d8a9099, 0x594b8d2e, 0x5408abf7, 0x50c9b640, 0x4e8ee645, 0x4a4ffbf2,
  0x470cdd2b, 0x43cdc09c, 0x7b827d21, 0x7f436096, 0x7200464f, 0x76c15bf8,
  0x68860bfd, 0x6c47164a, 0x61043093, 0x65c52d24, 0x119b4be9, 0x155a565e,
  0x18197087, 0x1cd86d30, 0x029f3d35, 0x065e2082, 0x0b1d065b, 0x0fdc1bec,
  0x3793a651, 0x3352bbe6, 0x3e119d3f, 0x3ad08088, 0x2497d08d, 0x2056cd3a,
  0x2d15ebe3, 0x29d4f654, 0xc5a92679, 0xc1683bce, 0xcc2b1d17, 0xc8ea00a0,
  0xd6ad50a5, 0xd26c4d12, 0xdf2f6bcb, 0xdbee767c, 0xe3a1cbc1, 0xe760d676,
  0xea23f0af, 0xeee2ed18, 0xf0a5bd1d, 0xf464a0aa, 0xf9278673, 0xfde69bc4,
  0x89b8fd09, 0x8d79e0be, 0x803ac667, 0x84fbdbd0, 0x9abc8bd5, 0x9e7d9662,
  0x933eb0bb, 0x97ffad0c, 0xafb010b1, 0xab710d06, 0xa6322bdf, 0xa2f33668,
  0xbcb4666d, 0xb8757bda, 0xb5365d03, 0xb1f740b4,
};

/* ===========================================================================
 * FUNCTION : TwcDpiScte35_ParseSpliceInfo
 * ADDRESS  : 0x00418364 .. 0x0041858e   (IDA ea 0x418364)
 * SOURCE   : ../I2jGstLib/TwcDpiScte35.c:216
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x6a9c4
 * SUMMARY  : Decode a splice_info_section (table_id 0xFC) into *self.  Full
 *            body decode only for splice_insert (cmd 5); returns 0 on
 *            success/cancelled, 1 bad table_id, 2 unsupported command.
 * ========================================================================= */
int __cdecl TwcDpiScte35_ParseSpliceInfo(TwcDpiScte35SpliceInfo *self, guint8 *data)
{
  guint32 pts_lo;
  guint8 cmd;
  guint8 *p;      /* cursor over the splice_insert command bytes */
  guint8 t0;      /* first byte of scte35_splice_time / scte35_break_duration */
  guint32 w;

  memset(self, 0, sizeof(TwcDpiScte35SpliceInfo));
  if ( *data == 0xFC )                                  /* table_id check */
  {
    self->splice_command_type = data[13];
    /* 33-bit pts_adjustment: bits 31..0 big-endian at data[5..8], bit 32 in
     * data[4] bit0.  Faithful to the asm: the 64-bit high word is
     * (lo >> 31) | (data[4] & 1) - i.e. the low word's sign bit OR'd with
     * bit 32. */
    pts_lo = _byteswap_ulong(*(guint32 *)(data + 5));
    self->pts_adjustment = ((gint64)((pts_lo >> 31) | (data[4] & 1)) << 32) | pts_lo;
    cmd = data[13];
    if ( cmd == 0 )                       /* splice_null: nothing to decode */
      return 0;
    if ( cmd == 5 )                       /* splice_insert */
    {
      self->cmd_splice_insert.splice_event_id = _byteswap_ulong(*(guint32 *)(data + 14));
      self->cmd_splice_insert.splice_event_cancel_indicator = data[18] >> 7;
      if ( (data[18] & 0x80u) != 0 )      /* event cancelled: body absent */
        return 0;
      self->cmd_splice_insert.out_of_network_indicator = data[19] >> 7;
      self->cmd_splice_insert.program_splice_flag = (data[19] & 0x40) != 0;
      self->cmd_splice_insert.duration_flag = (data[19] & 0x20) != 0;
      self->cmd_splice_insert.splice_immediate_flag = (data[19] & 0x10) != 0;
      if ( (data[19] & 0x40) != 0 )       /* program_splice_flag */
      {
        p = data + 20;
        if ( self->cmd_splice_insert.program_splice_flag != 0
          && self->cmd_splice_insert.splice_immediate_flag == 0 )
        {
          /* scte35_splice_time at data[20]: time_specified_flag = bit7. */
          t0 = data[20];
          if ( t0 >= 0 )                  /* bit7 == 0: no PTS follows */
          {
            p = data + 21;
          }
          else
          {
            /* 33-bit PTS: bit 32 in t0 bit0, bits 31..0 big-endian at
             * data[21..24].  (The raw form adds ((u64)data[21] >> 8), which
             * is identically 0.) */
            pts_lo = _byteswap_ulong(*(guint32 *)(data + 21));
            self->cmd_splice_insert.pts = ((guint64)(t0 & 1) << 32) | pts_lo;
            p = data + 25;
          }
        }
        if ( self->cmd_splice_insert.duration_flag != 0 )
        {
          /* scte35_break_duration at *p: auto_return = bit7, 33-bit
           * duration: bit 32 in byte0 bit0, bits 31..0 big-endian. */
          t0 = *p;
          self->cmd_splice_insert.auto_return = t0 >> 7;
          w = _byteswap_ulong(*(guint32 *)(p + 1));
          self->cmd_splice_insert.duration = ((gint64)(t0 & 1) << 32) | w;
          p += 5;
        }
        /* scte35_splice_insert_trailer */
        self->cmd_splice_insert.unique_program_id = _byteswap_ushort(*(guint16 *)p);
        self->cmd_splice_insert.avail_num = p[2];
        self->cmd_splice_insert.avails_expected = p[3];
        return 0;
      }
      else
      {
        /* Component splices (per-element events) are not supported. */
        g_printerr("DpiParse: Got component splice\n", 0);
        return 2;
      }
    }
    else
    {
      g_printerr("DpiParse: splice_command_type=%d\n", data[13]);
      return 2;
    }
  }
  else
  {
    g_printerr("DpiParse: Bad table_id=%d\n", *data);
    return 1;
  }
}

/* ===========================================================================
 * FUNCTION : TwcDpiScte35_FormatSpliceInfo
 * ADDRESS  : 0x00418590 .. 0x004187e6   (IDA ea 0x418590)
 * SOURCE   : ../I2jGstLib/TwcDpiScte35.c:332
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x6aafb
 * SUMMARY  : Serialize *self into splice_info_section bytes (header, optional
 *            splice_insert body, empty descriptor loop, MPEG CRC-32).
 *            Returns the total section length, or -1 for an unsupported
 *            splice_command_type.
 * ========================================================================= */
int __cdecl TwcDpiScte35_FormatSpliceInfo(TwcDpiScte35SpliceInfo *self, guint8 *data)
{
  guint8 *v2; /* walk pointer for the CRC over data[0 .. descriptor loop+1] */
  int splice_command_type;
  guint8 *v4; /* cursor where the trailer (descriptor_loop_length) goes */
  guint8 v5;
  int result;
  guint8 v7, v8, v9, v10;
  guint8 *v11;
  guint8 v12;
  guint32 v13;
  guint32 v14, v15, v16;

  v2 = data;
  *data = 0xFC;                                   /* table_id (raw: = -4) */
  data[1] = 0x30;                    /* 0x30: ssi=0, private=0, rsvd=11,
                                      * section_length bits 11..8 = 0 */
  data[2] = 0;                       /* section_length low (patched below) */
  data[3] = 0;                       /* protocol_version = 0 */
  /* 33-bit pts_adjustment, big-endian at data[4..8] (bit 32 in data[4] bit0) */
  data[4] = ((guint64)self->pts_adjustment >> 32) & 1;
  data[5] = ((guint32)self->pts_adjustment >> 24) & 0xFF;
  data[6] = ((guint32)self->pts_adjustment >> 16) & 0xFF;
  data[7] = ((guint32)self->pts_adjustment >> 8) & 0xFF;
  /* raw is one 16-bit store: data[8] = low byte, data[9] = 0 (cw_index) */
  data[8] = (guint8)self->pts_adjustment;
  data[9] = 0;                       /* cw_index */
  data[10] = 0xFF;                   /* rsvd3 */
  data[11] = 0xFF;                   /* rsvd2 | cmd_length bits 11..8 = 0xF */
  data[12] = 0xFF;                   /* cmd_length bits 7..0  => 0xFFF */
  splice_command_type = self->splice_command_type;
  data[13] = splice_command_type;
  v4 = data + 14;
  v5 = self->splice_command_type;
  if ( v5 != 0 )
  {
    if ( v5 != 5 )
    {
      g_printerr("DpiFormat: splice_command_type=%d\n", splice_command_type);
      return -1;
    }
    /* scte35_splice_insert_hdr: splice_event_id big-endian at data[14..17] */
    data[14] = (self->cmd_splice_insert.splice_event_id >> 24) & 0xFF;
    data[15] = (self->cmd_splice_insert.splice_event_id >> 16) & 0xFF;
    data[16] = (self->cmd_splice_insert.splice_event_id >> 8) & 0xFF;
    data[17] = self->cmd_splice_insert.splice_event_id & 0xFF;
    data[18] |= 0x7Fu;   /* dead store in the raw asm; overwritten next line */
    /* byte18: cancel_indicator = bit7, reserved bits6..0 = 0x7F */
    data[18] = (self->cmd_splice_insert.splice_event_cancel_indicator << 7) | 0x7F;
    if ( self->cmd_splice_insert.splice_event_cancel_indicator == 0 )
    {
      /* byte19: bits0..3 = 0xF (reserved2), bit4 splice_immediate_flag, bit5
       * duration_flag, bit6 program_splice_flag, bit7 out_of_network.
       * The raw builds this with 5 successive read-modify-write merges (each
       * merging one flag via & 0xNn masks); the result is this one byte. */
      v7 = data[19] | 0xF;
      data[19] = v7;
      v8 = (16 * (self->cmd_splice_insert.splice_immediate_flag & 1)) | v7 & 0xEF;
      data[19] = v8;
      v9 = (32 * (self->cmd_splice_insert.duration_flag & 1)) | v8 & 0xDF;
      data[19] = v9;
      v10 = ((self->cmd_splice_insert.program_splice_flag & 1) << 6) | v9 & 0xBF;
      data[19] = v10;
      data[19] = (self->cmd_splice_insert.out_of_network_indicator << 7) | v10 & 0x7F;
      v11 = data + 20;
      if ( self->cmd_splice_insert.program_splice_flag != 0 && self->cmd_splice_insert.splice_immediate_flag == 0 )
      {
        /* scte35_splice_time: time_specified_flag=1 | pts bit32 in byte0,
         * 32-bit PTS big-endian at data[21..24]. */
        data[20] = (((guint64)self->cmd_splice_insert.pts >> 32) & 1) | 0xFE;
        data[21] = ((guint32)self->cmd_splice_insert.pts >> 24) & 0xFF;
        data[22] = ((guint32)self->cmd_splice_insert.pts >> 16) & 0xFF;
        data[23] = ((guint32)self->cmd_splice_insert.pts >> 8) & 0xFF;
        data[24] = (guint32)self->cmd_splice_insert.pts & 0xFF;
        v11 = data + 25;
      }
      if ( self->cmd_splice_insert.duration_flag != 0 )
      {
        /* scte35_break_duration: auto_return = bit7, duration bit32 in
         * byte0 bit0, 32-bit duration big-endian at v11[1..4].  (Raw merges
         * the byte in two RMW steps; equivalent one-liner.) */
        v12 = (self->cmd_splice_insert.auto_return << 7)
            | (((guint64)self->cmd_splice_insert.duration >> 32) & 1) | 0x7E;
        *v11 = v12;
        v11[1] = ((guint32)self->cmd_splice_insert.duration >> 24) & 0xFF;
        v11[2] = ((guint32)self->cmd_splice_insert.duration >> 16) & 0xFF;
        v11[3] = ((guint32)self->cmd_splice_insert.duration >> 8) & 0xFF;
        v11[4] = (guint32)self->cmd_splice_insert.duration & 0xFF;
        v11 += 5;
      }
      /* scte35_splice_insert_trailer: unique_program_id big-endian */
      *v11 = (self->cmd_splice_insert.unique_program_id >> 8) & 0xFF;
      v11[1] = self->cmd_splice_insert.unique_program_id & 0xFF;
      v11[2] = self->cmd_splice_insert.avail_num;
      v11[3] = self->cmd_splice_insert.avails_expected;
      v4 = v11 + 4;
    }
  }
  *v4 = 0;                                        /* descriptor_loop_length = 0 */
  v4[1] = 0;
  result = v4 + 6 - data;                         /* total section length */
  data[2] = result - 3;                           /* section_length (low byte) */
  if ( result == 4 )
  {
    /* As decompiled: for this (never-taken for well-formed output) case the
     * four CRC bytes come out 0xFF.  Kept faithful. */
    v13 = 0xFF;
    v14 = 0xFF;
    v15 = 0xFF;
    v16 = 0xFF;
  }
  else
  {
    /* MPEG-2 CRC-32 over everything except the 4 CRC bytes (init 0xFFFFFFFF,
     * table-driven, no final xor). */
    v13 = 0xFFFFFFFFu;
    do
      v13 = (v13 << 8) ^ crc_tab[(v13 >> 24) ^ *v2++];
    while ( v2 != v4 + 2 );
    v14 = (v13 >> 24) & 0xFF;
    v15 = (v13 >> 16) & 0xFF;
    v16 = (v13 >> 8) & 0xFF;
  }
  v4[2] = (guint8)v14;                            /* CRC big-endian */
  v4[3] = (guint8)v15;
  v4[4] = (guint8)v16;
  v4[5] = (guint8)v13;
  return result;
}

/* ===========================================================================
 * FUNCTION : TwcDpiScte35_DumpSpliceInfo
 * ADDRESS  : 0x004187e8 .. 0x004189a6   (IDA ea 0x4187e8)
 * SOURCE   : ../I2jGstLib/TwcDpiScte35.c:462
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x6ac60
 * SUMMARY  : g_printerr() a human-readable decode of *self (command name from
 *            splice_command_type, plus the splice_insert fields).
 * ========================================================================= */
void __cdecl TwcDpiScte35_DumpSpliceInfo(TwcDpiScte35SpliceInfo *self)
{
  guint8 splice_command_type;
  const char *cmd_name;

  /* The raw output is an if-chain; it maps exactly onto these cases
   * (INFERRED restructuring, values/strings verbatim): */
  splice_command_type = self->splice_command_type;
  switch ( splice_command_type )
  {
    case 0:    cmd_name = "splice_null";          break;
    case 4:    cmd_name = "splice_schedule";      break;
    case 5:    cmd_name = "splice_insert";        break;
    case 6:    cmd_name = "time_signal";          break;
    case 7:    cmd_name = "bandwidth_reservation";break;
    case 0xFF: cmd_name = "private_command";      break;
    default:   cmd_name = "Reserved";             break;
  }
  g_printerr("pts_adj:        %lld\n", self->pts_adjustment);
  g_printerr("command:        %s (%d)\n", cmd_name, self->splice_command_type);
  if ( self->splice_command_type == 5 )
  {
    g_printerr("event_id:       %u\n", self->cmd_splice_insert.splice_event_id);
    g_printerr("cancel:         %d\n", self->cmd_splice_insert.splice_event_cancel_indicator);
    g_printerr("out_of_network: %d\n", self->cmd_splice_insert.out_of_network_indicator);
    g_printerr("program_splice: %d\n", self->cmd_splice_insert.program_splice_flag);
    g_printerr("duration_flag:  %d\n", self->cmd_splice_insert.duration_flag);
    g_printerr("immediate_flag: %d\n", self->cmd_splice_insert.splice_immediate_flag);
    g_printerr("pts:            %llu\n", self->cmd_splice_insert.pts);
    g_printerr("auto_return:    %d\n", self->cmd_splice_insert.auto_return);
    g_printerr("duration:       %llu\n", self->cmd_splice_insert.duration);
    g_printerr("unique_pgm_id:  %d\n", self->cmd_splice_insert.unique_program_id);
    g_printerr("avail_num:      %d\n", self->cmd_splice_insert.avail_num);
    g_printerr("avails_expected:%d\n", self->cmd_splice_insert.avails_expected);
  }
}
