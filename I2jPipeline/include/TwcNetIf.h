/* ===========================================================================
 * TwcNetIf.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *               I2JPipeline.exe; original source ../I2jGstLib/TwcNetIf.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * Network-interface helpers over the Win32 IP Helper API
 * (GetAdaptersAddresses): enumerate the host's adapters, find one by its
 * friendly name and translate friendly names into dotted-quad addresses /
 * interface indices for the pipeline's UDP input/output configuration
 * (command-line --bcstinif / --encoutif accept either an IP or a friendly
 * name such as "Local Area Connection").
 *
 * Key data structures
 * -------------------
 * TwcNetIfs -- wraps the IP_ADAPTER_ADDRESSES list (struct defined in the .c
 *              per DWARF); TwcNetIf is an INCOMPLETE TYPE in DWARF and is used
 *              as the element type of that list (i.e. IP_ADAPTER_ADDRESSES).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcNetIf.c  (7 functions, Hex-Rays export)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line.
 * =========================================================================== */
#ifndef TWCNETIF_H_INCLUDED
#define TWCNETIF_H_INCLUDED

#include <glib.h>
#include <windows.h>
#include <iptypes.h>      /* IP_ADAPTER_ADDRESSES and friends */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jGstLib/TwcNetIf.h:11 -- definition lives in TwcNetIf.c:24 (private). */

/* ../I2jGstLib/TwcNetIf.h:14 -- incomplete type in DWARF (forward declaration
 * only; the .c treats TwcNetIf * as IP_ADAPTER_ADDRESSES *). */

/* ../I2jGstLib/TwcNetIf.h:21  (def ../I2jGstLib/TwcNetIf.c:32, ea 0x42bfcc)
 * Snapshot the adapter list.  Passing self == NULL allocates the wrapper.
 * Returns self (or NULL on failure). */
TwcNetIfs *TwcNetIfs_Init(TwcNetIfs *self);
/* ../I2jGstLib/TwcNetIf.h:24  (def ../I2jGstLib/TwcNetIf.c:75, ea 0x42c084)
 * Free the snapshot and (always) the wrapper itself. */
void TwcNetIfs_Destroy(TwcNetIfs *self);
/* ../I2jGstLib/TwcNetIf.h:33  (def ../I2jGstLib/TwcNetIf.c:204, ea 0x42c4f4)
 * If *str names an adapter (friendly name), replace *str with its first IPv4
 * unicast address ("a.b.c.d") and, when ifIndex != NULL, set *ifIndex to the
 * adapter's IfIndex printed as "0.x.y.z". */
void TwcNetIfs_ConvertNetIfFriendlyName(TwcNetIfs *netifs, gchar **str,
                                        gchar **ifIndex);

/* CU-only declarations in DWARF (defs in ../I2jGstLib/TwcNetIf.c; no header
 * prototypes recovered -- kept here for the source tree):
 *   :85  (ea 0x42c0a8) print the whole adapter list */
void TwcNetIfs_Dump(TwcNetIfs *self);
/*   :182 (ea 0x42c484) find an adapter by friendly name */
TwcNetIf *TwcNetIfs_FindByFriendlyName(TwcNetIfs *self, gchar *name);
/*   :234 (ea 0x42c5d4) first IPv4 unicast address of one adapter */
gchar *TwcNetIf_GetIpV4Addr(TwcNetIf *self_);
/*   :261 (ea 0x42c628) IfIndex of one adapter as "0.x.y.z" */
gchar *TwcNetIf_GetIfIndex(TwcNetIf *self_);

#endif /* TWCNETIF_H_INCLUDED */
