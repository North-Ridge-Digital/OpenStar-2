/* TwcNielsenApi.h -- C API of the TWC wrapper around the Nielsen Watermark SDK.
 *
 * Reconstructed from TwcNielsenApi.dll (1,299,456 bytes, PE timestamp
 * 0x56211ED7 = 2015-10-16 15:59:19 UTC, MSVC 2010 linker 10.0, "Debug" build,
 * static CRT, subsystem 3; PDB
 * C:\Users\I2Dev\.jenkins\jobs\I2JrPipeline\workspace\i2Jr\pc\src\apps\prod\gstreamer\BuildVs\Debug\TwcNielsenApi.pdb).
 * Identical bytes in the HD tree and on the Jr unit.
 *
 * Header name and the sample-format enum are confirmed by the DWARF of
 * I2jPipeline.exe (decl_file ../TwcNielsenApi/TwcNielsenApi.h, lines 33-37;
 * caller CU ../I2jGstLib/TwcNielsenEncoder.c).  The handle type
 * "struct TwcNeilsenEnc_s" (sic, "Neilsen") is a DWARF declaration-only
 * struct.  Exports @1..@20 are cdecl, C linkage, alphabetical.
 * Parameter names/types: from the caller prototypes in src/TwcNielsenEncoder.c
 * and from the bodies in TwcNielsenApi.cpp.
 */
#ifndef TWC_NIELSEN_API_H
#define TWC_NIELSEN_API_H

#ifdef TWC_NIELSEN_API_EXPORTS
#define TWC_NIELSEN_API __declspec(dllexport)
#else
#define TWC_NIELSEN_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* DWARF: TwcNielsenApi.h:33 (anonymous enum), typedef at :37.  The third
 * enumerator is named "TwcNielsenEnc_SampFmt_" in the DWARF (sic). */
typedef enum {
    TwcNielsenEnc_SampFmt_16 = 2,
    TwcNielsenEnc_SampFmt_32 = 4,
    TwcNielsenEnc_SampFmt_ = 5
} TwcNielsenEnc_SampFmt;

typedef struct TwcNeilsenEnc_s TwcNeilsenEnc_t;   /* INFERRED typedef name */

/* data: called with the watermarked PCM and its length in sample frames;
 * error: SDK error code (0 = warning/info) and message. */
typedef void (*TwcNielsenEnc_DataCb)(void *ctx, unsigned char *data, int numSamps);
typedef void (*TwcNielsenEnc_ErrorCb)(void *ctx, int code, const char *msg);

TWC_NIELSEN_API void  TwcNielsenEnc_Dump(struct TwcNeilsenEnc_s *enc);                 /* @1  */
TWC_NIELSEN_API int   TwcNielsenEnc_GetEncOpts(struct TwcNeilsenEnc_s *enc);           /* @2  */
TWC_NIELSEN_API int   TwcNielsenEnc_GetInsertionMode(struct TwcNeilsenEnc_s *enc);     /* @3  */
TWC_NIELSEN_API int   TwcNielsenEnc_GetNumChans(struct TwcNeilsenEnc_s *enc);          /* @4  */
TWC_NIELSEN_API void  TwcNielsenEnc_GetSid(struct TwcNeilsenEnc_s *enc, int *sid,
                                           char *check, int *isFd);                     /* @5  */
TWC_NIELSEN_API int   TwcNielsenEnc_GetTime(struct TwcNeilsenEnc_s *enc);              /* @6  */
TWC_NIELSEN_API int   TwcNielsenEnc_GetTimeCodeType(struct TwcNeilsenEnc_s *enc);      /* @7  */
TWC_NIELSEN_API struct TwcNeilsenEnc_s *TwcNielsenEnc_Init(void);                      /* @8  */
TWC_NIELSEN_API void  TwcNielsenEnc_Push(struct TwcNeilsenEnc_s *enc, void *buf,
                                         int numSamps);                                 /* @9  */
TWC_NIELSEN_API void  TwcNielsenEnc_SetDataCallback(struct TwcNeilsenEnc_s *enc,
                                                    TwcNielsenEnc_DataCb cb, void *ctx); /* @10 */
TWC_NIELSEN_API void  TwcNielsenEnc_SetEncOpts(struct TwcNeilsenEnc_s *enc, int opts);  /* @11 */
TWC_NIELSEN_API void  TwcNielsenEnc_SetErrorCallback(struct TwcNeilsenEnc_s *enc,
                                                     TwcNielsenEnc_ErrorCb cb, void *ctx); /* @12 */
TWC_NIELSEN_API void  TwcNielsenEnc_SetInsertionMode(struct TwcNeilsenEnc_s *enc, int mode); /* @13 */
TWC_NIELSEN_API void  TwcNielsenEnc_SetNumChans(struct TwcNeilsenEnc_s *enc, int numChans);  /* @14 */
TWC_NIELSEN_API void  TwcNielsenEnc_SetSampleFormat(struct TwcNeilsenEnc_s *enc,
                                                    TwcNielsenEnc_SampFmt fmt);         /* @15 */
TWC_NIELSEN_API void  TwcNielsenEnc_SetSid(struct TwcNeilsenEnc_s *enc, int sid,
                                           const char *check, int isFd);                /* @16 */
TWC_NIELSEN_API void  TwcNielsenEnc_SetTime(struct TwcNeilsenEnc_s *enc, int time);    /* @17 */
TWC_NIELSEN_API void  TwcNielsenEnc_SetTimeCodeType(struct TwcNeilsenEnc_s *enc, int type); /* @18 */
TWC_NIELSEN_API void  TwcNielsenEnc_Start(struct TwcNeilsenEnc_s *enc);                /* @19 */
TWC_NIELSEN_API void  TwcNielsenEnc_Stop(struct TwcNeilsenEnc_s *enc);                 /* @20 */

#ifdef __cplusplus
}
#endif
#endif /* TWC_NIELSEN_API_H */
