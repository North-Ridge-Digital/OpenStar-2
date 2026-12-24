/* TwcDolbyDecoderApi.c -- forwarders TwcDolbyDecoderApi_udc_<fn> -> ddpi_udc_<fn>.
 *
 * Each export of the original DLL is an incremental-link JMP thunk to a body
 * of identical shape (MSVC 2010 /Od /RTC1; checked with capstone by
 * scratch fwdcheck.py, see docs/WRAPPERS.md): the caller's arguments are
 * pushed unchanged, the vendor entry point is called, its int result is
 * returned.  No other TWC code is in the DLL.  Everything else in .text is
 * the statically linked Dolby UDC decoder library (Intel C compiler objects) and the static MSVC 2010 CRT (vendor code, not reconstructed).
 * Per function: export-table entry (an ILT JMP thunk), the forwarder body it
 * jumps to, and the vendor function the body calls (image base 0x10000000).
 */
#define TWC_DOLBY_DECODER_API_EXPORTS
#include "TwcDolbyDecoderApi.h"

#ifndef TWC_HAVE_DOLBY_UDC_SDK
/* Vendor entry points; provided by the vendor static library
 * (or wrappers/vendor_stubs for verification builds).  INFERRED names: the
 * TWC export name with the wrapper prefix replaced by 'ddpi_udc_'. */
int ddpi_udc_addbytes(void *p_udchdl, const char *p_buf, size_t nbytes, int inputidx, size_t *p_bytesconsumed, int *p_timeslicecomplete);
int ddpi_udc_close(void *p_udchdl);
int ddpi_udc_closedebug(void *p_udchdl);
int ddpi_udc_get_licensetype(void *p_udchdl, int *p_licensetype);
int ddpi_udc_getframe_mdat(void *p_udchdl, int a1, int a2, void *p_mdat);
int ddpi_udc_getoutparam(void *p_udchdl, int outidx, int paramid, void *p_value, size_t *p_size);
int ddpi_udc_getprocessparam(void *p_udchdl, int paramid, void *p_value, size_t *p_size);
int ddpi_udc_gettimeslice_mdat(void *p_udchdl, int a1, void *p_mdat);
int ddpi_udc_open(const ddpi_udc_query_ip *p_inparams, void *p_outputbuffer, void *p_udchdl);
int ddpi_udc_opendebug(const ddpi_udc_query_ip *p_inparams, void *p_outputbuffer, void *p_udchdl);
int ddpi_udc_processtimeslice(void *p_udchdl, ddpi_udc_pt_op *p_ptop);
int ddpi_udc_query(ddpi_udc_query_op *p_outparams);
int ddpi_udc_query_mem(const ddpi_udc_query_ip *p_inparams, ddpi_udc_query_mem_op *p_outparams);
int ddpi_udc_set_license(void *p_udchdl, const void *p_license, int a2, int a3);
int ddpi_udc_setoutparam(void *p_udchdl, int outidx, int paramid, const void *p_value, size_t size);
int ddpi_udc_setprocessparam(void *p_udchdl, int paramid, const void *p_value, size_t size);
#endif

/* @1  export thunk 0x1003E8F2 -> body 0x100409B0; calls vendor 0x10042520 */
int TwcDolbyDecoderApi_udc_addbytes(void *p_udchdl, const char *p_buf, size_t nbytes, int inputidx, size_t *p_bytesconsumed, int *p_timeslicecomplete)
{
    return ddpi_udc_addbytes(p_udchdl, p_buf, nbytes, inputidx, p_bytesconsumed, p_timeslicecomplete);
}

/* @2  export thunk 0x1003EB81 -> body 0x10040DA0; calls vendor 0x10043350 */
int TwcDolbyDecoderApi_udc_close(void *p_udchdl)
{
    return ddpi_udc_close(p_udchdl);
}

/* @3  export thunk 0x1003E172 -> body 0x10040E50; calls vendor 0x100433B0 */
int TwcDolbyDecoderApi_udc_closedebug(void *p_udchdl)
{
    return ddpi_udc_closedebug(p_udchdl);
}

/* @4  export thunk 0x1003EB95 -> body 0x10040D40; calls vendor 0x10043390 */
int TwcDolbyDecoderApi_udc_get_licensetype(void *p_udchdl, int *p_licensetype)
{
    return ddpi_udc_get_licensetype(p_udchdl, p_licensetype);
}

/* @5  export thunk 0x1003E320 -> body 0x10040C80; calls vendor 0x100432D0 */
int TwcDolbyDecoderApi_udc_getframe_mdat(void *p_udchdl, int a1, int a2, void *p_mdat)
{
    return ddpi_udc_getframe_mdat(p_udchdl, a1, a2, p_mdat);
}

/* @6  export thunk 0x1003EA82 -> body 0x10040BB0; calls vendor 0x100423C0 */
int TwcDolbyDecoderApi_udc_getoutparam(void *p_udchdl, int outidx, int paramid, void *p_value, size_t *p_size)
{
    return ddpi_udc_getoutparam(p_udchdl, outidx, paramid, p_value, p_size);
}

/* @7  export thunk 0x1003E23F -> body 0x10040B50; calls vendor 0x10042280 */
int TwcDolbyDecoderApi_udc_getprocessparam(void *p_udchdl, int paramid, void *p_value, size_t *p_size)
{
    return ddpi_udc_getprocessparam(p_udchdl, paramid, p_value, p_size);
}

/* @8  export thunk 0x1003E226 -> body 0x10040C20; calls vendor 0x10043150 */
int TwcDolbyDecoderApi_udc_gettimeslice_mdat(void *p_udchdl, int a1, void *p_mdat)
{
    return ddpi_udc_gettimeslice_mdat(p_udchdl, a1, p_mdat);
}

/* @9  export thunk 0x1003F2FC -> body 0x10040950; calls vendor 0x10041140 */
int TwcDolbyDecoderApi_udc_open(const ddpi_udc_query_ip *p_inparams, void *p_outputbuffer, void *p_udchdl)
{
    return ddpi_udc_open(p_inparams, p_outputbuffer, p_udchdl);
}

/* @10  export thunk 0x1003F252 -> body 0x10040DF0; calls vendor 0x10041EF0 */
int TwcDolbyDecoderApi_udc_opendebug(const ddpi_udc_query_ip *p_inparams, void *p_outputbuffer, void *p_udchdl)
{
    return ddpi_udc_opendebug(p_inparams, p_outputbuffer, p_udchdl);
}

/* @11  export thunk 0x1003E69F -> body 0x10040A20; calls vendor 0x10043090 */
int TwcDolbyDecoderApi_udc_processtimeslice(void *p_udchdl, ddpi_udc_pt_op *p_ptop)
{
    return ddpi_udc_processtimeslice(p_udchdl, p_ptop);
}

/* @12  export thunk 0x1003EBF9 -> body 0x100408A0; calls vendor 0x10040EA0 */
int TwcDolbyDecoderApi_udc_query(ddpi_udc_query_op *p_outparams)
{
    return ddpi_udc_query(p_outparams);
}

/* @13  export thunk 0x1003F0EF -> body 0x100408F0; calls vendor 0x10040F80 */
int TwcDolbyDecoderApi_udc_query_mem(const ddpi_udc_query_ip *p_inparams, ddpi_udc_query_mem_op *p_outparams)
{
    return ddpi_udc_query_mem(p_inparams, p_outparams);
}

/* @14  export thunk 0x1003F07C -> body 0x10040CE0; calls vendor 0x10043370 */
int TwcDolbyDecoderApi_udc_set_license(void *p_udchdl, const void *p_license, int a2, int a3)
{
    return ddpi_udc_set_license(p_udchdl, p_license, a2, a3);
}

/* @15  export thunk 0x1003EC8F -> body 0x10040AE0; calls vendor 0x10042050 */
int TwcDolbyDecoderApi_udc_setoutparam(void *p_udchdl, int outidx, int paramid, const void *p_value, size_t size)
{
    return ddpi_udc_setoutparam(p_udchdl, outidx, paramid, p_value, size);
}

/* @16  export thunk 0x1003E627 -> body 0x10040A80; calls vendor 0x10041F10 */
int TwcDolbyDecoderApi_udc_setprocessparam(void *p_udchdl, int paramid, const void *p_value, size_t size)
{
    return ddpi_udc_setprocessparam(p_udchdl, paramid, p_value, size);
}
