/* ===========================================================================
 * TwcLocalOutMgr.h - "TwcLocalOutMgr" GObject output manager: local
 *              video/audio preview sinks (desktop window / fakesink / file)
 *              for the TWC IntelliStar 2 HD I2 Pipeline.  Reconstructed from
 *              DWARF of I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2).
 *
 * TwcLocalOutMgr is a subclass of the TwcOutMgr base class (the "output
 *            manager" abstraction; see ../I2jGstLib/TwcOutMgr.h).  Its
 *            open() builds a per-instance GStreamer chain
 *              queue -> videoconvert -> deinterlace -> <video sink>
 *              queue -> audioconvert -> audioresample -> <audio sink>
 *            with element names vid_local_*<N> / aud_local_*<N> (N = inst_no,
 *            a counter taken from the class at instance init), and get_pad()
 *            exposes the chain's "sink" pads upstream.
 *
 * Traceability
 * ------------
 * Types   : DWARF _TwcLocalOutMgr (TwcLocalOutMgr.h:51),
 *           _TwcLocalOutMgrClass (:80), enums (:29, :40),
 *           _TwcOutMgr/_TwcOutMgrClass (TwcOutMgr.h:43/:52),
 *           enum _twcanon_12c86 (TwcOutMgr.h:32) -
 *           include_raw/hd/types_twc.h:1820-1845/:1902-1917,
 *           include_raw\hd\types_enums.h:94-114
 * Original: ../I2jGstLib/TwcLocalOutMgr.c / TwcLocalOutMgr.h / TwcOutMgr.h
 * INFERRED: struct tags "TwcLocalOutMgr_s" etc. (DWARF typedefs were
 *           typedef struct _TwcLocalOutMgr TwcLocalOutMgr).  The TwcOutMgr*
 *           bodies below are duplicated from TwcOutMgr.h so this header is
 *           self-contained (DWARF-exact layout).
 * ========================================================================= */

#ifndef TWCLOCALOUTMGR_H
#define TWCLOCALOUTMGR_H

#include <glib.h>    /* GObject-2.0: GObject/GObjectClass/gchar/gboolean */
#include <gst/gst.h> /* GStreamer-1.0: GstBin/GstPad/GstElement */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* From ../I2jGstLib/TwcCcQueue.h / TwcA52MetaQueue.h (other CUs) - only
 * referenced through TwcOutMgrClass vfuncs here. */

/* DWARF: ../I2jGstLib/TwcOutMgr.h:32 */

/* DWARF: ../I2jGstLib/TwcOutMgr.h:43  (size 16) - base class instance */

/* DWARF: ../I2jGstLib/TwcOutMgr.h:52  (size 100) - base class vtable */

/* DWARF: ../I2jGstLib/TwcLocalOutMgr.h:29 */

/* DWARF: ../I2jGstLib/TwcLocalOutMgr.h:40 */

/* DWARF: ../I2jGstLib/TwcLocalOutMgr.h:51  (size 80) */

/* DWARF: ../I2jGstLib/TwcLocalOutMgr.h:80  (size 104) */

/* GObject boilerplate (original ../I2jGstLib/TwcLocalOutMgr.c:10/:18) */
GType        twc_local_out_mgr_get_type(void); /* ea=0x4065c0 G_DEFINE_TYPE */
void         twc_local_out_mgr_init(TwcLocalOutMgr *self); /* :265 ea=0x405f24 */
TwcLocalOutMgr *twc_local_out_mgr_new(void);   /* :18  ea=0x40664c g_object_new */

#endif /* TWCLOCALOUTMGR_H */
