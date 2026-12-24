#ifndef I2J_RECON_TWCPRCPLAYER_H
#define I2J_RECON_TWCPRCPLAYER_H

/* ===========================================================================
 * TwcPrcPlayer.h -- reconstructed interface of ../I2jGstLib/prc/TwcPrcPlayer.c
 *
 * Pre-recorded clip player: splices TwcFileDecodeBin pads into the live
 * TwcInputSelector path and synthesizes a clip-local timeline (29.97fps video
 * / 32 ms audio frames).  Types reconstructed from .debug_info (original
 * ../I2jGstLib/prc/TwcPrcPlayer.h not recovered; +off = DWARF offsets).
 * ===========================================================================*/

#include <glib.h>
#include <gst/gst.h>

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void TwcPrcPlayerStream_Block(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:357 ea=0x434174 */
void TwcPrcPlayerStream_Connect(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:373 ea=0x4341ac */
void TwcPrcPlayerStream_Destroy1(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:430 ea=0x4342c4 */
void TwcPrcPlayerStream_Destroy2(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:439 ea=0x434304 */
TwcPrcPlayer_State TwcPrcPlayerStream_GetState(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:282 ea=0x433f34 */
void TwcPrcPlayerStream_Init(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:274 ea=0x433f28 */
int TwcPrcPlayerStream_Stop(TwcPrcPlayerStream * self, gint64 stop_ts);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:413 ea=0x43427c */
int TwcPrcPlayer_Destroy(TwcPrcPlayer * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:500 ea=0x4343e0 */
TwcPrcPlayer_State TwcPrcPlayer_GetState(TwcPrcPlayer * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:566 ea=0x434650 */
int TwcPrcPlayer_Init(TwcPrcPlayer * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:481 ea=0x434388 */
int TwcPrcPlayer_Start(TwcPrcPlayer * self, gint64 start_ts, gint64 stop_ts, gchar * filePath);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:655 ea=0x434704 */
const char * TwcPrcPlayer_State_String(TwcPrcPlayer_State s);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:464 ea=0x43436c */
int TwcPrcPlayer_Stop(TwcPrcPlayer * self, gint64 stop_ts);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:758 ea=0x434ac4 */
TwcCcQueueSrc * _GetBcstCcQueueSrc(TwcPrcPlayer * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:8 */
GstPadProbeReturn pr_blocking_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:225 ea=0x433e28 */
GstPadProbeReturn pr_timeshift_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:24 ea=0x433968 */

#endif /* I2J_RECON_TWCPRCPLAYER_H */
