/* TwcDolbyDecoderApi.h -- TWC wrapper around the Dolby UDC (Unified Decoder) SDK.
 *
 * Reconstructed from TwcDolbyDecoderApi.dll (652,800 bytes, PE timestamp
 * 0x56211ED9 = 2015-10-16 15:59:21 UTC, MSVC 2010 linker 10.0, "Debug" build,
 * static CRT; PDB ...\gstreamer\BuildVs\Debug\TwcDolbyDecoderApi.pdb).
 * Identical bytes in the HD tree and on the Jr unit.
 * Vendor part: Dolby UDC decoder library ("Unpublished work.  Copyright
 * 2003-2012 Dolby Laboratories"), built with the Intel C compiler (runtime
 * string "Intel compiler, version %d"); header ../DolbyDecSdk/include/udc_api.h
 * per the DWARF of I2jPipeline.exe.
 * Exports @1..@16 are cdecl and in alphabetical order.  Types used by the
 * pipeline come from the DWARF (wrappers/boundary/udc_api_dwarf.h); parameter
 * types of entry points the pipeline never calls are INFERRED from arity only.
 */
#ifndef TWC_DOLBY_DECODER_API_H
#define TWC_DOLBY_DECODER_API_H

#ifdef TWC_HAVE_DOLBY_UDC_SDK
#include <udc_api.h>
#elif defined(TWCTYPE_ddpi_udc_query_ip_DEFINED)
/* I2jPipeline build: the udc_api.h types already come from the DWARF
 * umbrella (include/TwcDwarfTypes.h, included first), which is the single
 * definition site there; the boundary copy would redefine them. */
#include <stddef.h>
#else
#include <stddef.h>
#include "../boundary/udc_api_dwarf.h"
#endif

#ifdef TWC_DOLBY_DECODER_API_EXPORTS
#define TWC_DOLBY_DECODER_API __declspec(dllexport)
#else
#define TWC_DOLBY_DECODER_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif

TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_addbytes(void *p_udchdl, const char *p_buf, size_t nbytes, int inputidx, size_t *p_bytesconsumed, int *p_timeslicecomplete);  /* @1 callers TwcDbyDec.c (2) */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_close(void *p_udchdl);  /* @2 callers TwcDbyDec.c (2) */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_closedebug(void *p_udchdl);  /* @3 unused by I2jPipeline */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_get_licensetype(void *p_udchdl, int *p_licensetype);  /* @4 unused; INFERRED param types */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_getframe_mdat(void *p_udchdl, int a1, int a2, void *p_mdat);  /* @5 unused; INFERRED param types */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_getoutparam(void *p_udchdl, int outidx, int paramid, void *p_value, size_t *p_size);  /* @6 unused; INFERRED param types */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_getprocessparam(void *p_udchdl, int paramid, void *p_value, size_t *p_size);  /* @7 unused; INFERRED param types */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_gettimeslice_mdat(void *p_udchdl, int a1, void *p_mdat);  /* @8 unused; INFERRED param types */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_open(const ddpi_udc_query_ip *p_inparams, void *p_outputbuffer, void *p_udchdl);  /* @9 caller TwcDbyDec.c */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_opendebug(const ddpi_udc_query_ip *p_inparams, void *p_outputbuffer, void *p_udchdl);  /* @10 unused; INFERRED same shape as open */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_processtimeslice(void *p_udchdl, ddpi_udc_pt_op *p_ptop);  /* @11 callers TwcDbyDec.c (2) */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_query(ddpi_udc_query_op *p_outparams);  /* @12 caller TwcDbyDec.c */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_query_mem(const ddpi_udc_query_ip *p_inparams, ddpi_udc_query_mem_op *p_outparams);  /* @13 caller TwcDbyDec.c */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_set_license(void *p_udchdl, const void *p_license, int a2, int a3);  /* @14 unused; INFERRED param types */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_setoutparam(void *p_udchdl, int outidx, int paramid, const void *p_value, size_t size);  /* @15 unused; INFERRED param types */
TWC_DOLBY_DECODER_API int TwcDolbyDecoderApi_udc_setprocessparam(void *p_udchdl, int paramid, const void *p_value, size_t size);  /* @16 callers TwcDbyDec.c (4): ids 0,7,2,3 with 4-byte ints */

#ifdef __cplusplus
}
#endif
#endif /* TWC_DOLBY_DECODER_API_H */
