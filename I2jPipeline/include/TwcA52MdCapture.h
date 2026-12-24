/* ===========================================================================
 * TwcA52MdCapture.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                      I2JPipeline.exe; original source
 *                      ../I2jGstLib/TwcA52MdCapture.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * Per-stream capture of Dolby Digital (A/52, AC-3) bitstream metadata: a pad
 * probe on the a52parse source pad parses each buffer's BSI (Bit Stream
 * Information) with TwcA52b_ParseBsi and forwards it, timestamped by PTS, to
 * a TwcA52MetaQueueSrc for consumers (e.g. TwcEncoderOutMgr audio parameters).
 *
 * Key data structures
 * -------------------
 * TwcA52MdCapture -- the capture object: owning parser element, queue source,
 * the most recently parsed BSI, a next-PTS cursor and trace counters.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcA52MdCapture.c  (5 functions, Hex-Rays export)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line
 * (from .ida/hd/dwarf_types.json via scripts/g1_types.py).
 * =========================================================================== */
#ifndef TWCA52MDCAPTURE_H_INCLUDED
#define TWCA52MDCAPTURE_H_INCLUDED

#include <glib.h>
#include <gst/gst.h>          /* GstElement, GstPad, GstPadProbeInfo */

#include "TwcA52b.h"          /* TwcA52b_bsi_t  (decl ../I2jGstLib/TwcA52b.h:85) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* TwcA52MetaQueueSrc (decl ../I2jGstLib/TwcA52MetaQueue.h:11) -- forward
 * declaration instead of including TwcA52MetaQueue.h: this TU only passes
 * the pointer, and the sibling header currently redefines several types
 * owned here (see the group report; integration pass pending). */
void TwcA52MetaQueueSrc_AddMd(TwcA52MetaQueueSrc *self, long long int pts,
                              TwcA52b_bsi_t *metaData); /* def
                              ../I2jGstLib/TwcA52MetaQueue.c:99 */

/* ../I2jGstLib/TwcA52MdCapture.h:14 .. :27 -- the struct body completes the
 * DWARF anonymous tag _twcanon_b362d, which the sibling reconstruction
 * include/TwcA52b.h forward-typedefs as TwcA52MdCapture (its line 263:
 * "typedef struct _twcanon_b362d TwcA52MdCapture;").  Completing the tag keeps
 * a single definition whichever header is seen first; the fallback typedef
 * below covers standalone use. */
#ifndef I2J_RECON_TWCA52B_H
#endif

/* ../I2jGstLib/TwcA52MdCapture.h:34  (def ../I2jGstLib/TwcA52MdCapture.c:18, ea 0x43b844) */
void TwcA52MdCapture_Init(TwcA52MdCapture *self, TwcA52MetaQueueSrc *mdQueueSrc);
/* ../I2jGstLib/TwcA52MdCapture.h:37  (def ../I2jGstLib/TwcA52MdCapture.c:27, ea 0x43b860) */
void TwcA52MdCapture_Destroy(TwcA52MdCapture *self);
/* ../I2jGstLib/TwcA52MdCapture.h:40  (def ../I2jGstLib/TwcA52MdCapture.c:34, ea 0x43b864) */
void TwcA52MdCapture_Start(TwcA52MdCapture *self, GstElement *audioParser);
/* declared CU-only in DWARF (../I2jGstLib/TwcA52MdCapture.c:52, ea 0x43b8b8);
 * not present in TwcA52MdCapture.h decls -- kept here for the source tree. */
void TwcA52MdCapture_Stop(TwcA52MdCapture *self);
/* Pad probe, CU-only decl (../I2jGstLib/TwcA52MdCapture.c:59, ea 0x43b74c). */
GstPadProbeReturn TwcA52MdCapture_probe(GstPad *pad, GstPadProbeInfo *info,
                                        gpointer user_data);

#endif /* TWCA52MDCAPTURE_H_INCLUDED */
