/* TwcDolbyEncoderApi.c -- forwarders TwcDolbyEncoderApi_enc_<fn> -> ddpi_enc_<fn>.
 *
 * Each export of the original DLL is an incremental-link JMP thunk to a body
 * of identical shape (MSVC 2010 /Od /RTC1; checked with capstone by
 * scratch fwdcheck.py, see docs/WRAPPERS.md): the caller's arguments are
 * pushed unchanged, the vendor entry point is called, its int result is
 * returned.  No other TWC code is in the DLL.  Everything else in .text is
 * the statically linked Dolby ddp_enc51 encoder library and MSVCR100 start-up code (vendor code, not reconstructed).
 * Per function: export-table entry (an ILT JMP thunk), the forwarder body it
 * jumps to, and the vendor function the body calls (image base 0x10000000).
 */
#define TWC_DOLBY_ENCODER_API_EXPORTS
#include "TwcDolbyEncoderApi.h"

#ifndef TWC_HAVE_DOLBY_ENC_SDK
/* Vendor entry points; provided by the vendor static library
 * (or wrappers/vendor_stubs for verification builds).  INFERRED names: the
 * TWC export name with the wrapper prefix replaced by 'ddpi_enc_'. */
int ddpi_enc_close(enc_instance *p_enc);
int ddpi_enc_getdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5);
int ddpi_enc_getparams(enc_instance *p_enc, int pgm, int nparams, ddpi_enc_param *p_params);
int ddpi_enc_open(enc_instance **pp_enc, const ddpi_enc_static_params *p_static, ddpi_enc_memory_pool *p_pool, twc_ddpi_enc_errcb p_errcb, void *p_cbdata);
int ddpi_enc_process(enc_instance *p_enc, const ddpi_enc_process_ip *p_ip, ddpi_enc_process_op *p_op);
int ddpi_enc_query(ddpi_enc_query_op *p_op);
int ddpi_enc_querymem(const ddpi_enc_static_params *p_static, ddpi_enc_querymem_op *p_op);
int ddpi_enc_setdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5);
int ddpi_enc_setparams(enc_instance *p_enc, int pgm, int nparams, const ddpi_enc_param *p_params);
#endif

/* @1  export thunk 0x1005EB77 -> body 0x1005FDC0; calls vendor 0x10066E80 */
int TwcDolbyEncoderApi_enc_close(enc_instance *p_enc)
{
    return ddpi_enc_close(p_enc);
}

/* @2  export thunk 0x1005E8AC -> body 0x1005FCF0; calls vendor 0x10065320 */
int TwcDolbyEncoderApi_enc_getdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5)
{
    return ddpi_enc_getdata(p_enc, a1, a2, a3, a4, a5);
}

/* @3  export thunk 0x1005E59B -> body 0x1005FC20; calls vendor 0x10064C70 */
int TwcDolbyEncoderApi_enc_getparams(enc_instance *p_enc, int pgm, int nparams, ddpi_enc_param *p_params)
{
    return ddpi_enc_getparams(p_enc, pgm, nparams, p_params);
}

/* @4  export thunk 0x1005E0C8 -> body 0x1005FB50; calls vendor 0x10063340 */
int TwcDolbyEncoderApi_enc_open(enc_instance **pp_enc, const ddpi_enc_static_params *p_static, ddpi_enc_memory_pool *p_pool, twc_ddpi_enc_errcb p_errcb, void *p_cbdata)
{
    return ddpi_enc_open(pp_enc, p_static, p_pool, p_errcb, p_cbdata);
}

/* @5  export thunk 0x1005E04B -> body 0x1005FD60; calls vendor 0x10065730 */
int TwcDolbyEncoderApi_enc_process(enc_instance *p_enc, const ddpi_enc_process_ip *p_ip, ddpi_enc_process_op *p_op)
{
    return ddpi_enc_process(p_enc, p_ip, p_op);
}

/* @6  export thunk 0x1005EBD1 -> body 0x1005FAA0; calls vendor 0x100625E0 */
int TwcDolbyEncoderApi_enc_query(ddpi_enc_query_op *p_op)
{
    return ddpi_enc_query(p_op);
}

/* @7  export thunk 0x1005E4F6 -> body 0x1005FAF0; calls vendor 0x10062790 */
int TwcDolbyEncoderApi_enc_querymem(const ddpi_enc_static_params *p_static, ddpi_enc_querymem_op *p_op)
{
    return ddpi_enc_querymem(p_static, p_op);
}

/* @8  export thunk 0x1005EC3F -> body 0x1005FC80; calls vendor 0x10064DF0 */
int TwcDolbyEncoderApi_enc_setdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5)
{
    return ddpi_enc_setdata(p_enc, a1, a2, a3, a4, a5);
}

/* @9  export thunk 0x1005E2A3 -> body 0x1005FBC0; calls vendor 0x10064280 */
int TwcDolbyEncoderApi_enc_setparams(enc_instance *p_enc, int pgm, int nparams, const ddpi_enc_param *p_params)
{
    return ddpi_enc_setparams(p_enc, pgm, nparams, p_params);
}
