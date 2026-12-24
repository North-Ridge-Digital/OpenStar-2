/* TwcFrameTestData.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcFrameTestData.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * Scripted per-frame test data generator: synthesizes closed captions (from a
 * 1427-entry script of {delay,c1,c2} records), a 1-second-in-10 GPI blip and a
 * wall-clock VITC into a TsiiUserFrameHeader going to the video card
 * (TsiiUserFrame "user frame" message, tsii_user_msg_structure.h).  Used by the
 * frame mixers (TwcFrameMux testGen at TwcFrameMux struct +1132, and the
 * CirrusSink test path) when TWC wants synthetic VBI on the output.
 *
 * KEY STRUCTURES: TwcFrameTestData (DWARF _twcanon_36950, TwcFrameTestData.h:32,
 * size 16), CcTestRec (_twcanon_36869, TwcFrameTestData.h:9, size 3).
 *
 * GStreamer hook-in: none directly (plain data generator called from the
 * frame-mux handoff path).
 */
#ifndef TWC_FRAMETESTDATA_H
#define TWC_FRAMETESTDATA_H

#include <glib.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- tsii_user_msg_structure.h excerpt (EXTERNAL header,
 * ../../../../../../common/src/messages/tsii_user_msg_structure.h) ---------- */
#include <stdint.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* tsii_user_msg_structure.h:32 (size 4). */

/* tsii_user_msg_structure.h:41 (size 4). */

/* tsii_user_msg_structure.h:49 (size 4). */

/* tsii_user_msg_structure.h:57 (size 48). */

/* --- TwcFrameTestData.h --------------------------------------------------- */

/* CcTestRec -- ../I2jGstLib/TwcFrameTestData.h:9/14 (size 3). */

/* What to synthesize -- ../I2jGstLib/TwcFrameTestData.h:22/29. */

/* TwcFrameTestData -- ../I2jGstLib/TwcFrameTestData.h:32/40 (size 16). */

void TwcFrameTestData_Init(TwcFrameTestData *self);
void TwcFrameTestData_GenCc(TwcFrameTestData *self, unsigned char *c1, unsigned char *c2);
void TwcFrameTestData_Gen(TwcFrameTestData *self, TsiiUserFrameHeader *hdr);

#ifdef __cplusplus
}
#endif
#endif /* TWC_FRAMETESTDATA_H */
