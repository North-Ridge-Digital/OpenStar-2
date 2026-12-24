/* TwcVideoMixer.h - types for the "twcvideomixer" / "Video mixer 2" element
 * CU, ../I2jGstLib/TwcVideoMixer.c (+ pad type from TwcVideoMixerPad.h,
 * blend tables from TwcVideoMixerBlend.h).  DWARF-derived from
 * I2JPipeline.exe (see src/TwcVideoMixer.c header for provenance). */
#ifndef TWCVIDEOMIXER_H
#define TWCVIDEOMIXER_H

#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/base/gstcollectpads.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* DWARF: ../I2jGstLib/TwcVideoMixerBlend.h:26-28 */

/* DWARF: ../I2jGstLib/TwcVideoMixer.h:61 */


/* DWARF: ../I2jGstLib/TwcVideoMixerPad.h:55 (size 448) */

/* DWARF: ../I2jGstLib/TwcVideoMixerPad.h:72 (size 116) */
#ifndef TWCTYPE_TwcVideoMixerPadClass_DEFINED
#define TWCTYPE_TwcVideoMixerPadClass_DEFINED
typedef struct _GstVideoMixer2PadClass { GstPadClass parent_class; } TwcVideoMixerPadClass;
#endif /* TWCTYPE_TwcVideoMixerPadClass_DEFINED */

/* DWARF: ../I2jGstLib/TwcVideoMixer.c:144 (size 176) - per-pad collect state. */

/* DWARF: ../I2jGstLib/TwcVideoMixer.h:74 (size 592) */

/* DWARF: ../I2jGstLib/TwcVideoMixer.h:137 (size 248) */
#ifndef TWCTYPE_TwcVideoMixerClass_DEFINED
#define TWCTYPE_TwcVideoMixerClass_DEFINED
typedef struct _GstVideoMixer2Class { GstElementClass parent_class; } TwcVideoMixerClass;
#endif /* TWCTYPE_TwcVideoMixerClass_DEFINED */

GType gst_videomixer2_get_type(void);
GType gst_videomixer2_pad_get_type(void);

#endif /* TWCVIDEOMIXER_H */
