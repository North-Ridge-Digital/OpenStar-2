#ifndef I2J_RECON_TWCGSTUTIL_H
#include <stdio.h>   /* FILE (F5) */
#define I2J_RECON_TWCGSTUTIL_H

/* ===========================================================================
 * TwcGstUtil.h -- reconstructed interface of ../I2jGstLib/TwcGstUtil.c
 *
 * GStreamer utility kit: --include arg expansion (with if/else/endif), the
 * props.cfg property-file DSL (TwcGstUtilPropFileReader), property get/set by
 * serialized value and queue/element debug dumps.  Types reconstructed from
 * .debug_info (original header ../I2jGstLib/TwcGstUtil.h not recovered).
 * ===========================================================================*/

#include <glib.h>
#include <gst/gst.h>

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void TwcGstUtilPropFileReader_AddSubstitution(TwcGstUtilPropFileReader * self, const char * var, const char * value);  /* ../I2jGstLib/TwcGstUtil.c:494 ea=0x43f010 */
void TwcGstUtilPropFileReader_Init(TwcGstUtilPropFileReader * self, GstBin * bin);  /* ../I2jGstLib/TwcGstUtil.c:483 ea=0x43eff0 */
gboolean TwcGstUtilPropFileReader_IsTrueExpr(TwcGstUtilPropFileReader * self, const gchar * txt);  /* ../I2jGstLib/TwcGstUtil.c:502 */
int TwcGstUtilPropFileReader_ProcessFile(TwcGstUtilPropFileReader * self, const gchar * propsFile);  /* ../I2jGstLib/TwcGstUtil.c:527 ea=0x43f080 */
void TwcGstUtilPropFileReader_UnrefElems(TwcGstUtilPropFileReader * self, GstElement * * es, int n);  /* ../I2jGstLib/TwcGstUtil.c:514 ea=0x43f054 */
void TwcGstUtil_DumpElements(GstBin * bin, const char * wild, int nest, int opts);  /* ../I2jGstLib/TwcGstUtil.c:98 ea=0x43ebc8 */
int TwcGstUtil_DumpQueues(GstBin * bin, const char * wild, int nest);  /* ../I2jGstLib/TwcGstUtil.c:14 ea=0x43e930 */
void TwcGstUtil_ExpandArgs(int * argc_, char * * * argv_);  /* ../I2jGstLib/TwcGstUtil.c:441 ea=0x43eedc */
GList * TwcGstUtil_ExpandArgsInclude(GList * args, char * inc, gboolean ifx);  /* ../I2jGstLib/TwcGstUtil.c:343 ea=0x43e5e0 */
char * TwcGstUtil_ExpandArgsNextArg(FILE * file);  /* ../I2jGstLib/TwcGstUtil.c:239 */
gboolean TwcGstUtil_ExpandArgs_IsTrueExpr(const gchar * txt);  /* ../I2jGstLib/TwcGstUtil.c:328 */
gchar * TwcGstUtil_GetProperty(GstElement * element, const gchar * prop_name);  /* ../I2jGstLib/TwcGstUtil.c:203 ea=0x43ee30 */
int TwcGstUtil_SetProperty(GstElement * element, const gchar * prop_name, const gchar * value_str);  /* ../I2jGstLib/TwcGstUtil.c:157 ea=0x43ed4c */

#endif /* I2J_RECON_TWCGSTUTIL_H */
