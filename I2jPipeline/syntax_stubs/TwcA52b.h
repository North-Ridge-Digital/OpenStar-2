/* SYNTAX-GATE STUB -- PROVISIONAL.  Owner: the refine group of ../I2jGstLib/TwcA52b.c.
 * DWARF-derived minimal declarations for syntax checking only; the canonical
 * reconstruction goes to include/TwcA52b.h from that group and takes precedence
 * once present (compile with -Iinclude before -Isyntax_stubs). */
#ifndef STUB_TWCA52B_H
#define STUB_TWCA52B_H

#include <glib.h>

/* ../I2jGstLib/TwcA52b.h:23 .. :85 (size 32) -- A/52 (AC-3) Bit Stream
 * Information captured from one access unit.  INFER: member layout beyond
 * the size is not reconstructed here (the capture code treats the struct as
 * an opaque record); the canonical include/TwcA52b.h owns the definition. */
typedef struct TwcA52b_ebsi_s TwcA52b_bsi_t;
struct TwcA52b_ebsi_s {
    unsigned char opaque[32];
};

/* ../I2jGstLib/TwcA52b.h:92 (def ../I2jGstLib/TwcA52b.c:89, ea 0x4399c4) */
int TwcA52b_ParseBsi(unsigned char *p, TwcA52b_bsi_t *bsi, int include_volatile);

#endif
