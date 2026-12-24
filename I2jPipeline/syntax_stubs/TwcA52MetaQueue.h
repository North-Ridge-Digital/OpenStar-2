/* SYNTAX-GATE STUB -- PROVISIONAL.  Owner: the refine group of
 * ../I2jGstLib/TwcA52MetaQueue.c.  DWARF-derived minimal declarations for
 * syntax checking only; canonical file: include/TwcA52MetaQueue.h (wins once
 * present). */
#ifndef STUB_TWCA52METAQUEUE_H
#define STUB_TWCA52METAQUEUE_H

#include <glib.h>
#include "TwcA52b.h"

typedef struct TwcA52MetaQueue_s TwcA52MetaQueue;

/* ../I2jGstLib/TwcA52MetaQueue.h:26 .. :40 (size 40) -- producer registration
 * in the shared A/52-metadata queue.  DWARF-observed members: next (+0),
 * mainSrc (+28), winSrcs (+32), lastData (+36); full definition owned by
 * include/TwcA52MetaQueue.h. */
typedef struct TwcA52MetaQueueSrc_s TwcA52MetaQueueSrc;
struct TwcA52MetaQueueSrc_s {
    unsigned char opaque[40];
};

/* ../I2jGstLib/TwcA52MetaQueue.h:49 (def ../I2jGstLib/TwcA52MetaQueue.c:99,
 * ea 0x43b1dc) */
void TwcA52MetaQueueSrc_AddMd(TwcA52MetaQueueSrc *self, long long int pts,
                              TwcA52b_bsi_t *metaData);

#endif
