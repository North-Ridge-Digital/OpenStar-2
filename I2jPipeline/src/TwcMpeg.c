/* TwcMpeg.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/TwcMpeg.c
 *
 * PURPOSE: parse MPEG video user_data (and H.264 SEI payload) blocks carrying
 * ATSC A/53 ("GA94") closed captions plus a TWC-private trailing time-code
 * block (struct a53_TWCVITC_s, TwcMpeg.c:111 -- "TWCVITC": A/53-style vertical
 * interval time code with one-hot-ish encoded digits, decoded through the
 * static reverse map rmap, recovered from .rdata 0x49089b).  Results accumulate in VBIData_t: up to 32
 * CC triplets and up to 4 packed VITCs (0xHHMMSSTT) per frame, which downstream
 * (TwcMpegUserData / TwcH264Sei) feed TwcCcQueue and the I2jTimeKeeper.
 *
 * INPUT LAYOUT (per the decompiled index math; offsets as consumed by the code):
 *   [typeIx]      user_data_type_code   (3 = cc_data section, 5 = TWCVITC block)
 *   [flagsIx]     process_em/proc_cc/additional flags + cc_count (low 5 bits)
 *   [ccBase..]    cc_count * 3 bytes of cc_data_pkt
 *   after the cc section the parser scans forward (skipping 0x00 stuffing) for
 *   a second user_data_type_code == 5 (the VITC block), then walks its records
 *   (length nibble at recIx+8, data at recIx+9, 22 bytes per decoded VITC).
 *   With the "GA94" 4-byte identifier present the whole thing starts at +4.
 *   procFlags&1 (set by the SEI hook) means "payload starts at the
 *   user_data_type_code already" (identifier consumed upstream).
 *
 * KEY STRUCTURES: VBIData_t, CCData_t, VITCData_t, TwcPtsAndVitc (include/TwcMpeg.h),
 * a53_TWCVITC_s (below).
 *
 * GStreamer hook-in: none directly; called from TwcMpegUserData (mpegvideoparse
 * user_data callback) and TwcH264Sei (h264parse "twc-hook").
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcMpeg.c; address comments per function.
 * The static digit decode table rmap (block-static, :218) was read from .rdata
 * 0x49089b (a 4-bit bit-reverse map).
 *
 */

#include <string.h>
#include <glib.h>
#include <gst/gst.h>
#include "TwcMpeg.h"

/* ---------------------------------------------------------------------------
 * TWC-private TWCVITC bit record -- ../I2jGstLib/TwcMpeg.c:111 (size 12).
 * The named bitfields below are the DWARF names verbatim.  NOTE: the parser
 * does NOT access these by name; it decodes the digits through rmap from
 * packed nibbles (see TwcMpegParseUserData), so this struct documents the wire
 * format only.
 * ------------------------------------------------------------------------ */
#ifndef TWCTAG_a53_TWCVITC_s_DEFINED
#define TWCTAG_a53_TWCVITC_s_DEFINED
struct a53_TWCVITC_s {          /* IDA tag a53_TWCVITC_s */
    unsigned char tv_frame_units;       /* +0, bitfield */
    unsigned char marker_bit0;          /* +0, bitfield */
    unsigned char tv_frame_tens;        /* +1, bitfield */
    unsigned char marker_bit1;          /* +1, bitfield */
    unsigned char marker_bit2;          /* +2, bitfield */
    unsigned char drop_frame_flag;      /* +2, bitfield */
    unsigned char color_frame_flag;     /* +2, bitfield */
    unsigned char marker_bit4;          /* +3, bitfield */
    unsigned char tv_seconds_units;     /* +3, bitfield */
    unsigned char marker_bit3;          /* +3, bitfield */
    unsigned char field_phase_flag;     /* +4, bitfield */
    unsigned char tv_seconds_tens;      /* +4, bitfield */
    unsigned char marker_bit5;          /* +4, bitfield */
    unsigned char tv_minutes_units_hi;  /* +5, bitfield */
    unsigned char marker_bit6;          /* +5, bitfield */
    unsigned char marker_bit8;          /* +6, bitfield */
    unsigned char tv_minutes_units_lo;  /* +6, bitfield */
    unsigned char marker_bit7;          /* +6, bitfield */
    unsigned char marker_bit10;         /* +7, bitfield */
    unsigned char tv_minutes_ten;       /* +7, bitfield */
    unsigned char marker_bits9;         /* +7, bitfield */
    unsigned char tv_hours_units;       /* +8, bitfield */
    unsigned char marker_bit11;         /* +8, bitfield */
    unsigned char marker_bit12;         /* +9 */
    unsigned char markerbit13;          /* +10, bitfield */
    unsigned char tv_hours_tens;        /* +10, bitfield */
    unsigned char crc;                  /* +11, bitfield */
    unsigned char markerbit14;          /* +11, bitfield */
};
#endif /* TWCTAG_a53_TWCVITC_s_DEFINED */
typedef struct a53_TWCVITC_s a53_TWCVITC;

/* rmap: see TwcMpegParseUserData (DWARF block-static at :218). */

/* ===========================================================================
 * FUNCTION : TwcMpegParseUserData
 * ADDRESS  : 0x00409fb0 .. 0x0040a337   (IDA ea 0x409fb0)
 * SOURCE   : ../I2jGstLib/TwcMpeg.c:157
 * SUMMARY  : Append A/53 closed captions and TWC TWCVITC time codes from one
 *            user_data payload to *vbi.  Returns TwcMpegParseUserDataFlags bits
 *            (AtscId|Cc|Vitc|VitcBad|VitcTooMany); callers test bit Cc (&2) to
 *            know a frame's VBI is ready.
 * ========================================================================= */
int TwcMpegParseUserData(VBIData_t *vbi, unsigned char *ud, int procFlags)
{
    /* DWARF block-static rmap[16] (:218), .rdata 0x49089b: 4-bit bit-reverse
     * map used to decode the TWCVITC digits. */
    static const unsigned char rmap[16] = {
        0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 };
    int      flags;        /* result bitmask being accumulated */
    int      typeIx;       /* index of the user_data_type_code byte */
    int      flagsIx;      /* index of the flags/cc_count byte */
    int      ccBase;       /* index of the first cc_data triplet */
    int      postCcBase;   /* scan base just past the cc section */
    int      retBase;      /* value returned for "cc only" outcomes (2, or 3
                            * when the GA94 identifier was present) */
    int      vitcRecIx;    /* scan index of the current TWCVITC record */
    unsigned char typeCode;
    unsigned char ccCount;
    int      ccBytes;
    int      scanIx;
    unsigned char blkType;
    int      nRecsP1;      /* (record count from flags byte) + 1 */
    int      iRec;
    int      recDataIx;    /* index of the current record's decoded data */
    int      recLen;       /* ud[vitcRecIx+8] & 0x1F (record length nibble) */
    unsigned char *tc;     /* -> record bytes decoded as TWCVITC digits */
    unsigned char frameU, frameT;   /* frame units/tens  */
    unsigned char secU, secT;       /* second units/tens */
    unsigned char minU;             /* minute units      */
    int           minT;             /* minute tens       */
    unsigned char hourU, hourT;     /* hour units/tens   */
    unsigned char frm, sec;
    int           min_, hour_;
    int           packed;           /* VITCData_t 0xHHMMSSTT */
    int           nVitc;

    if ((procFlags & 1) != 0) {
        /* Payload starts at user_data_type_code (SEI hook path). */
        vitcRecIx  = 2;
        postCcBase = 4;
        ccBase     = 3;
        retBase    = 2;
        flagsIx    = 1;
        typeIx     = 0;
        flags      = 0;
    } else {
        /* Full payload: expect the ATSC "GA94" identifier first (raw compares
         * the dword byte-swapped == 0x47413934 = 'G','A','9','4'). */
        if (GUINT32_SWAP_LE_BE(*(guint32 *)ud) != 0x47413934)
            return 0;
        vitcRecIx  = 6;
        postCcBase = 8;
        ccBase     = 7;
        retBase    = 3;
        flagsIx    = 5;
        typeIx     = 4;
        flags      = TwcMpegParseUserDataFlags_AtscId;
    }

    typeCode = ud[typeIx];
    if (typeCode == 3) {
        /* --- cc_data section: copy triplets into the VBI accumulator ------- */
        ccCount = (unsigned char)(ud[flagsIx] & 0x1F);
        if (vbi->cc_count + (unsigned)ccCount > 0x20) {
            g_printerr("TwcMpegParseUserData: clobber cc\n");
            return retBase;
        }
        ccBytes = 3 * ccCount;
        memcpy(&vbi->CCData[vbi->cc_count], &ud[ccBase], ccBytes);
        vbi->cc_count = (unsigned char)(vbi->cc_count + ccCount);
        if ((procFlags & 1) != 0)
            return retBase;             /* SEI hook: one block per call */

        /* Full payload: scan past 0x00 stuffing for a trailing type-5 block. */
        scanIx = postCcBase + ccBytes;
        blkType = ud[postCcBase + ccBytes];
        if (blkType == 0) {
            ++scanIx;
            for (;;) {
                blkType = ud[scanIx];
                if (blkType != 0)
                    break;
                ++scanIx;
            }
        }
        if (blkType != 5)
            return retBase;
        flagsIx   = scanIx + 1;         /* record-count byte of the VITC block */
        vitcRecIx = scanIx + 2;
        flags     = retBase;            /* cc seen (+ AtscId when applicable) */
    } else if (typeCode != 5) {
        return flags;
    }

    /* --- TWCVITC block: decode up to 4 time codes ------------------------- */
    if ((ud[flagsIx] & 0x1F) == 0)
        return flags;
    nRecsP1 = (ud[flagsIx] & 0x1F) + 1;
    iRec = 1;
    nVitc = 0;
    for (;;) {
        recDataIx = vitcRecIx + 9;
        recLen    = ud[vitcRecIx + 8] & 0x1F;
        /* Record discriminator: a small header at +6 and length nibble 4 at
         * +8 identifies a decodeable TWCVITC record; otherwise skip 3*recLen
         * bytes of record payload plus its size prefix. [TWC-private framing;
         * kept verbatim from the decompilation.] */
        if ((unsigned char)(ud[vitcRecIx + 6] >> 3) <= 5u && recLen == 4)
            break;
        vitcRecIx = 3 * recLen + recDataIx
                    + (unsigned char)((((ud[3 * recLen + recDataIx] >> 2) & 0x1F) + 5) >> 3) + 1;
lbl_next_rec:
        if (++iRec == nRecsP1)
            return flags;
    }

    tc = &ud[recDataIx];
    frameU = rmap[tc[0] & 0xF];
    frameT = (unsigned char)(rmap[tc[1] & 3] >> 2);
    secU   = rmap[(tc[3] >> 2) & 0xF];
    secT   = (unsigned char)(rmap[(tc[4] >> 1) & 0x7] >> 1);
    minU   = rmap[(tc[6] >> 4) & 3 | (4 * (tc[5] & 3))];
    minT   = rmap[(tc[7] >> 3) & 0x7] >> 1;
    hourU  = rmap[tc[8] & 0xF];
    hourT  = (unsigned char)(rmap[tc[10] >> 6] >> 2);

    frm    = (unsigned char)(frameU + 10 * frameT);
    sec    = (unsigned char)(secU + 10 * secT);
    min_   = minU + 10 * minT;
    hour_  = hourU + 2 * (5 * hourT);   /* == hourU + 10 * hourT */

    if (frameU > 9u || frameT > 3u || secU > 9u || secT > 5u
        || minU > 9u || (unsigned char)minT > 5u || hourU > 9u || hourT > 2u) {
        vbi->vitc_count = 0;
        return flags | TwcMpegParseUserDataFlags_VitcBad
                   | TwcMpegParseUserDataFlags_Vitc;      /* 0xC */
    }

    packed = (sec << 8) | frm | ((unsigned char)(min_ & 0xFF) << 16) | (hour_ << 24);
    if (nVitc <= 3) {
        vbi->vitc[nVitc++] = (VITCData_t)packed;
        vbi->vitc_count = (unsigned char)nVitc;
        vitcRecIx += 22;                /* next record (decoded size) */
        flags |= TwcMpegParseUserDataFlags_Vitc;
        goto lbl_next_rec;
    }
    g_printerr("too many vitcs vitc\n");
    return flags | TwcMpegParseUserDataFlags_VitcTooMany
               | TwcMpegParseUserDataFlags_Vitc;          /* 0x14 */
}
