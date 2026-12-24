#ifndef I2J_RECON_TWCEMAUDIOMGR_H
#define I2J_RECON_TWCEMAUDIOMGR_H

/* ===========================================================================
 * TwcEmAudioMgr.h -- reconstructed interface of ../I2jGstLib/TwcEmAudioMgr.c
 *
 * Emergency-audio failover manager: builds the twc-input-selector based
 * audio source mux and auto-switches Normal/EM/Tone by scanning EM buffers
 * for silence.  Types reconstructed from .debug_info (original header
 * ../I2jGstLib/TwcEmAudioMgr.h not recovered; +off = DWARF member offset).
 * ===========================================================================*/

#include <glib.h>
#include <gst/gst.h>

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void TwcEmAudioMgr_DisplayStatus(TwcEmAudioMgr * self);  /* ../I2jGstLib/TwcEmAudioMgr.c:431 ea=0x478d48 */
/* TwcEmAudioMgr_GetSrcString (TwcEmAudioMgr.c:21) is file-static: no out-of-line copy exists in the binary. */
gboolean TwcEmAudioMgr_Init(TwcEmAudioMgr * self);  /* ../I2jGstLib/TwcEmAudioMgr.c:161 ea=0x4785fc */
GstPadProbeReturn TwcEmAudioMgr_Probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/TwcEmAudioMgr.c:85 ea=0x47843c */
gboolean TwcEmAudioMgr_SetSrc(TwcEmAudioMgr * self, TwcEmAudioMgrSrc src);  /* ../I2jGstLib/TwcEmAudioMgr.c:409 ea=0x478c7c */
void TwcEmAudioMgr_SetSrcLl(TwcEmAudioMgr * self, TwcEmAudioMgrSrc new_src);  /* ../I2jGstLib/TwcEmAudioMgr.c:44 */

#endif /* I2J_RECON_TWCEMAUDIOMGR_H */
