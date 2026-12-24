/* SYNTAX-GATE STUB -- PROVISIONAL.  Owner: the refine group of
 * ../I2jGstLib/TwcMpeg.c.  DWARF-derived minimal declarations for syntax
 * checking only; canonical file: include/TwcMpeg.h (wins once present). */
#ifndef STUB_TWCMPEG_H
#define STUB_TWCMPEG_H

/* ../I2jGstLib/TwcMpeg.h:14 (size 3) -- one closed-caption triple.  DWARF
 * records type/valid/rsvd as bitfields of one byte (widths not recorded). */
typedef struct CCData_s {
    unsigned char bitfields;    /* { type, valid, rsvd } bitfields at +0 */
    unsigned char payload[2];   /* +1 */
} CCData_t;

/* VITC time-code record (4 bytes, embedded x4 in VBIData_t). */
typedef struct {
    unsigned char opaque[4];    /* members not recovered */
} VITCData_t;

/* ../I2jGstLib/TwcMpeg.h:25 .. :33 (size 116) -- one VBI capture: VITC
 * stamps + closed captions + picture flags. */
typedef struct {
    unsigned char vitc_count;        /* +0 */
    unsigned char cc_count;          /* +1 */
    unsigned char top_field_first;   /* +2 */
    unsigned char repeat_first_field;/* +3 */
    VITCData_t vitc[4];              /* +4 */
    CCData_t CCData[32];             /* +20 */
} VBIData_t;

#endif
