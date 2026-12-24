/* ===========================================================================
 * TwcGstPlugIns.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                    I2JPipeline.exe; original source
 *                    ../I2jGstLib/TwcGstPlugIns.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * One-call registration of the in-house TWC GStreamer elements ("TwcGstSdk"
 * plugins, statically linked into I2JPipeline.exe).  TwcGstPlugIns_Install
 * takes a bitmask of plugin groups and calls each group's *_install() entry
 * point (each of which registers one or more GstElement types with the
 * registry).  See the ELEMENT/INSTALLER INVENTORY in src/TwcGstPlugIns.c.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcGstPlugIns.c  (1 function, Hex-Rays export)
 * Prototype provenance: ../I2jGstLib/TwcGstPlugIns.h:41 (DWARF).
 * =========================================================================== */
#ifndef TWCGSTPLUGINS_H_INCLUDED
#define TWCGSTPLUGINS_H_INCLUDED

#include <glib.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jGstLib/TwcGstPlugIns.h:41  (def ../I2jGstLib/TwcGstPlugIns.c:17, ea 0x4536a4)
 * Install the TWC plugin groups selected by 'flags' (one bit per group; see
 * the inventory in src/TwcGstPlugIns.c).  Always returns 0. */
int TwcGstPlugIns_Install(guint64 flags);

#endif /* TWCGSTPLUGINS_H_INCLUDED */
