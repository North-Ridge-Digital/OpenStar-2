/* TwcDwarfTypes.h -- gate umbrella for the DWARF type universe.
 *
 * Reconstruction scaffolding (not an original header): the refined sources
 * include this so they compile standalone against the types recovered from
 * .debug_info.  With -DTWCG3_SHARED_TYPES (src/ pass) the FULL dump is used
 * and the GROUP 3 headers contribute prototypes only; without it
 * (header self-check pass) the dump omits the types the headers define.
 */
#ifndef G3_TWCDWARFTYPES_H
#define G3_TWCDWARFTYPES_H

#include <glib.h>
#include <gst/gst.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>

#ifdef TWCG3_SHARED_TYPES
#include "twc_all_types.h"
#else
#include "twc_types_narrow.h"
#endif

/* ---- Hex-Rays/IDA decompiler intrinsics seen in the export ---- */
#ifndef __PAIR64__
#define __PAIR64__(h, l) (((guint64)(guint32)(h) << 32) | (guint32)(l))
#define __SPAIR64__(h, l) __PAIR64__(h, l)
#define __ROL2__(x, n) ((guint16)((((guint16)(x)) << (n)) | (((guint16)(x)) >> (16 - (n)))))
#define __ROL4__(x, n) ((guint32)((((guint32)(x)) << (n)) | (((guint32)(x)) >> (32 - (n)))))
#define __ROR2__(x, n) __ROL2__(x, 16 - (n))
/* lvalue-capable: LODWORD/HIDWORD are assigned in the export */
#define LODWORD(x) (*(((guint32 *)&(x)) + 0))
#define HIDWORD(x) (*(((guint32 *)&(x)) + 1))
#endif

/* MSVCRT stdio array referenced by TwcLog.c (stdout = __iob[1]) */
extern FILE __iob[3];

#endif /* G3_TWCDWARFTYPES_H */
