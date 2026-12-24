/* TwcDolbyEncoderApi.h -- TWC wrapper around the Dolby Digital Plus encoder SDK.
 *
 * Reconstructed from TwcDolbyEncoderApi.dll (950,784 bytes, PE timestamp
 * 0x56211ED7 = 2015-10-16 15:59:19 UTC, MSVC 2010 linker 10.0, "Debug" build,
 * MSVCR100.dll; PDB ...\gstreamer\BuildVs\Debug\TwcDolbyEncoderApi.pdb).
 * Identical bytes in the HD tree and on the Jr unit.
 * Vendor part: Dolby "ddp_enc51" DD+ 5.1 encoder (source paths
 * ../../../../ddp_enc51/src/enc51_api.c, .../x86/enc51_utl.c; "Copyright
 * 2003-2012" and "2003-2013 Dolby Laboratories"); headers
 * ../DolbyEncSdk/include/enc_api.h, enc_api_params.h, dlb_buffer.h per the DWARF.
 * Exports @1..@9 are cdecl and in alphabetical order.  Types used by the
 * pipeline come from the DWARF (wrappers/boundary/enc_api_dwarf.h); parameter
 * types of entry points the pipeline never calls are INFERRED from arity only.
 */
#ifndef TWC_DOLBY_ENCODER_API_H
#define TWC_DOLBY_ENCODER_API_H

#ifdef TWC_HAVE_DOLBY_ENC_SDK
#include <enc_api.h>
#elif defined(TWCTYPE_ddpi_enc_param_DEFINED)
/* I2jPipeline build: the enc_api.h types already come from the DWARF
 * umbrella (include/TwcDwarfTypes.h, included first), which is the single
 * definition site there; the boundary copy would redefine them. */
#include <stddef.h>
#else
#include <stddef.h>
#include "../boundary/enc_api_dwarf.h"
#endif

/* Error/warning callback as used by TwcAc3Enc.c:enc_error (DWARF parameter
 * names of I2jPipeline.exe); INFERRED typedef name. */
typedef void (*twc_ddpi_enc_errcb)(int iserror, const char *p_msg, const char *p_file,
                                   int line, void *p_cbdata);

#ifdef TWC_DOLBY_ENCODER_API_EXPORTS
#define TWC_DOLBY_ENCODER_API __declspec(dllexport)
#else
#define TWC_DOLBY_ENCODER_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif

TWC_DOLBY_ENCODER_API int TwcDolbyEncoderApi_enc_close(enc_instance *p_enc);  /* @1 caller TwcAc3Enc.c */
TWC_DOLBY_ENCODER_API int TwcDolbyEncoderApi_enc_getdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5);  /* @2 unused; INFERRED param types */
TWC_DOLBY_ENCODER_API int TwcDolbyEncoderApi_enc_getparams(enc_instance *p_enc, int pgm, int nparams, ddpi_enc_param *p_params);  /* @3 unused; INFERRED mirror of setparams */
TWC_DOLBY_ENCODER_API int TwcDolbyEncoderApi_enc_open(enc_instance **pp_enc, const ddpi_enc_static_params *p_static, ddpi_enc_memory_pool *p_pool, twc_ddpi_enc_errcb p_errcb, void *p_cbdata);  /* @4 caller TwcAc3Enc.c */
TWC_DOLBY_ENCODER_API int TwcDolbyEncoderApi_enc_process(enc_instance *p_enc, const ddpi_enc_process_ip *p_ip, ddpi_enc_process_op *p_op);  /* @5 caller TwcAc3Enc.c */
TWC_DOLBY_ENCODER_API int TwcDolbyEncoderApi_enc_query(ddpi_enc_query_op *p_op);  /* @6 caller TwcAc3Enc.c */
TWC_DOLBY_ENCODER_API int TwcDolbyEncoderApi_enc_querymem(const ddpi_enc_static_params *p_static, ddpi_enc_querymem_op *p_op);  /* @7 caller TwcAc3Enc.c */
TWC_DOLBY_ENCODER_API int TwcDolbyEncoderApi_enc_setdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5);  /* @8 unused; INFERRED param types */
TWC_DOLBY_ENCODER_API int TwcDolbyEncoderApi_enc_setparams(enc_instance *p_enc, int pgm, int nparams, const ddpi_enc_param *p_params);  /* @9 caller TwcAc3Enc.c (pgm 0) */

#ifdef __cplusplus
}
#endif
#endif /* TWC_DOLBY_ENCODER_API_H */
