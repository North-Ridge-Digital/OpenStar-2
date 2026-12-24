/* SYNTAX-GATE STUB -- PROVISIONAL.  Owner: the refine group of
 * ../I2jGstLib/TwcEss.c.  DWARF-derived declarations for syntax checking
 * only; canonical file: include/TwcEss.h (wins once present). */
#ifndef STUB_TWCESSENTIAL_H
#define STUB_TWCESSENTIAL_H

#include <glib.h>
#include <gst/gst.h>

typedef struct _TwcEss TwcEss;
typedef struct _TwcEssClass TwcEssClass;
struct TwcCcQueue_s;
typedef struct TwcCcQueue_s TwcCcQueue;

/* ../I2jGstLib/TwcEss.h:32 .. :39 */
typedef enum {
    TWC_ESS_PAD_ID_VID = 0,
    TWC_ESS_PAD_ID_AUD = 1,
    TWC_ESS_PAD_ID_DPI = 2,
    TWC_ESS_PAD_ID_AUD_EM = 3,
    TWC_ESS_PAD_ID_AUD_EM_DUPE = 4,
    TWC_ESS_PAD_ID_N = 5,
} TwcEssPadId;

/* ../I2jGstLib/TwcEss.h:44 (size 16) */
struct _TwcEss {
    GObject base;         /* +0 */
    GstBin * bin;         /* +12 */
};

/* ../I2jGstLib/TwcEss.h:53 (size 92) -- per-output "elementary stream
 * source" vtable. */
struct _TwcEssClass {
    GObjectClass parent_class;                              /* +0 */
    gboolean (*link_pad)(TwcEss *, TwcEssPadId, GstPad *, int, int); /* +68 */
    gboolean (*set_bps)(TwcEss *, int, int);                /* +72 */
    GstPad * (*get_pad)(TwcEss *, TwcEssPadId, int, int);   /* +76 */
    void (*set_ccq)(TwcEss *, TwcCcQueue *);                /* +80 */
    gboolean (*open)(TwcEss *, GstBin *);                   /* +84 */
    void (*discard)(TwcEss *, gboolean);                    /* +88 */
};

GType twc_ess_get_type(void);

#endif
