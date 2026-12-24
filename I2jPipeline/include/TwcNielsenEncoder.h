/* TwcNielsenEncoder.h - types for the "TwcNielsenEncoder" element CU
 * (../I2jGstLib/TwcNielsenEncoder.c).  DWARF-derived from I2JPipeline.exe
 * (see src/TwcNielsenEncoder.c header for provenance). */
#ifndef TWCNIELSENENCODER_H
#define TWCNIELSENENCODER_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* From ../TwcNielsenApi/TwcNielsenApi.h:33 (vendor SDK enum). */

/* Vendor encoder context (opaque; ../TwcNielsenApi). */
#ifndef TWCTYPE_TwcNeilsenEnc_s_DEFINED
#define TWCTYPE_TwcNeilsenEnc_s_DEFINED
typedef struct TwcNeilsenEnc_s TwcNeilsenEnc_s;
#endif /* TWCTYPE_TwcNeilsenEnc_s_DEFINED */

/* DWARF: ../I2jGstLib/TwcNielsenEncoder.c:69 (size 12) - GStreamer format ->
 * SDK sample-format mapping row (table gst_to_niel_fmt[] in .rdata). */

/* DWARF: ../I2jGstLib/TwcNielsenEncoder.h:31 (size 320) */

/* DWARF: ../I2jGstLib/TwcNielsenEncoder.h:62 (size 248) */

GType twc_nielsen_encoder_get_type(void);

#endif /* TWCNIELSENENCODER_H */
