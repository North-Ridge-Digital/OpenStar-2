/* TwcByteSwap.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/TwcByteSwap.h, decl lines 22..41).
 *
 * Purpose: "twcbyteswap" GStreamer element (GstBaseTransform subclass,
 * in-place).  Byte-swaps 16-bit or 32-bit audio/sample words in each buffer;
 * has an "auto" mode that sniffs the first word of the buffer against a
 * reference pattern to decide 2- vs 4-byte swapping.  SSE2 (_mm_shuffle_epi8
 * based) fast paths with scalar tails.
 *
 * GStreamer contract (registered as "twcbyteswap", plugin "twc_byte_swap",
 * static plugin init twc_byte_swap_plugin_init / install
 * twc_byte_swap_install):
 *   metadata : long-name "SwapBytes", class "Filter/Utility/Format",
 *              description "Swaps bytes.",
 *              author "Micahel Rubinstein <michael.rubinstein@weather.com>\n "
 *              (sic -- spelling is the original string at .rdata),
 *   pads     : sink template `sink_template`, src template `src_template`
 *              (GstBaseTransform in-place transform),
 *   vfuncs   : transform_ip = twc_byte_swap_transform_ip,
 *              set_property / get_property / finalize,
 *   properties:
 *     "swap-opt"      enum TwcByteSwapOpt (G_TYPE_ENUM registered as
 *                     "TwcByteSwap_swap_opt"), default TwcByteSwapOpt_auto2 (3),
 *                     flags 227 (READWRITE|STATIC_STRINGS... see note below)
 *     "auto-pattern"  uint [0 .. 0xFFFFFFFF], default 2935 (0xB77), flags 227
 *   Property flag values are recorded exactly as the immediate passed to
 *   g_param_spec_* in the binary (227 = G_PARAM_READABLE|G_PARAM_WRITABLE|
 *   G_PARAM_STATIC_STRINGS as rendered by this build's headers).
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcByteSwap.c
 * (9 functions at 0x00444578..0x0044511f).  Instance struct "struct
 * _TwcByteSwap" (size 400): GstBaseTransform parent + gint swap_opt (+392) +
 * gint32 auto_pattern (+396).  Class struct "struct _TwcByteSwapClass"
 * (size 416) = GstBaseTransformClass only.
 */
#ifndef TWC_BYTE_SWAP_H
#define TWC_BYTE_SWAP_H

#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstbasetransform.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif


/* Swapping options (original TwcByteSwap.h:22); enum type name registered
 * with GObject as "TwcByteSwap_swap_opt".  Body canonicalized to the
 * umbrella's tag _twcanon_102e5c; typedef split out (F1 dedupe). */
#ifndef TWCTAG__twcanon_102e5c_DEFINED
#define TWCTAG__twcanon_102e5c_DEFINED
enum _twcanon_102e5c {
    TwcByteSwapOpt_none  = 0,   /* no swapping                      */
    TwcByteSwapOpt_man2  = 1,   /* always swap 2-byte words         */
    TwcByteSwapOpt_man4  = 2,   /* always swap 4-byte words         */
    TwcByteSwapOpt_auto2 = 3,   /* sniff first word, swap 2-byte    */
    TwcByteSwapOpt_auto4 = 4    /* sniff first word, swap 4-byte    */
};
#endif /* TWCTAG__twcanon_102e5c_DEFINED */
#ifndef TWCTYPE_TwcByteSwapOpt_DEFINED
#define TWCTYPE_TwcByteSwapOpt_DEFINED
typedef enum _twcanon_102e5c TwcByteSwapOpt;
#endif /* TWCTYPE_TwcByteSwapOpt_DEFINED */



/* --- API ----------------------------------------------------------------- */
GType twc_byte_swap_get_type(void);
void  twc_byte_swap_install(void);   /* gst_plugin_register_static wrapper */

#ifdef __cplusplus
}
#endif
#endif /* TWC_BYTE_SWAP_H */
