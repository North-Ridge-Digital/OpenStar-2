/* TwcNielsenApi.cpp -- TWC wrapper code of TwcNielsenApi.dll.
 *
 * This file is the complete TWC-authored part of the DLL: the 20 exported C
 * functions (bodies 0x100012D0-0x10001A8A), two default callbacks
 * (0x10001240, 0x10001260) and the TwcNielsenEncCbClass adaptor (RTTI name
 * from the DLL; 0x10001DF0-0x10002030).  Everything else is the statically
 * linked Nielsen Watermark SDK (see NielsenSdkBoundary.h, docs/WRAPPERS.md).
 * Each function names its original address; behaviour and strings are taken
 * from the binary (decomp_native/TwcNielsenApi/TwcNielsenApi.c plus capstone
 * disassembly for the `this` registers that Hex-Rays dropped).
 */
#define _CRT_SECURE_NO_WARNINGS
#define TWC_NIELSEN_API_EXPORTS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "TwcNielsenApi.h"

#ifdef TWC_HAVE_NIELSEN_SDK
#include "NielsenWatermarkAPI.h"   /* INFERRED name of the vendor header */
#else
#include "NielsenSdkBoundary.h"
#endif

class TwcNielsenEncCbClass;

/* Handle, 0x3C bytes, malloc'd and zeroed by TwcNielsenEnc_Init.  Field
 * names INFERRED; offsets from the export bodies. */
struct TwcNeilsenEnc_s {
    unsigned short        sid;          /* +0x00 */
    char                  check[3];     /* +0x02 two check-digit chars + NUL */
    int                   bytesPerSamp; /* +0x08 SetSampleFormat: bits / 8 */
    int                   frameBytes;   /* +0x0C Start: bytesPerSamp * numChans */
    TwcNielsenEnc_DataCb  dataCb;       /* +0x10 */
    void                 *dataCtx;      /* +0x14 */
    TwcNielsenEnc_ErrorCb errCb;        /* +0x18 */
    void                 *errCtx;       /* +0x1C */
    CWatermarkParams     *params;       /* +0x20 */
    CCheckDigitParams    *auth;         /* +0x24 */
    TwcNielsenEncCbClass *cb;           /* +0x28 */
    void                 *reserved0;    /* +0x2C never written; passed to the SDK ctor */
    void                 *reserved1;    /* +0x30 never written; passed to the SDK ctor */
    CWatermarkAPI        *api;          /* +0x34 created by Start */
    int                   started;      /* +0x38 */
};

/* TwcNielsenEncCbClass (0x18 bytes): IWatermarkCallback + owning handle at
 * +0x14.  vftable 0x1011AC9C = { scalar deleting dtor 0x10001FE0,
 * OnData 0x10001F10, OnError 0x10001F80 }. */
class TwcNielsenEncCbClass : public IWatermarkCallback {
public:
    /* 0x10001DF0 */
    explicit TwcNielsenEncCbClass(TwcNeilsenEnc_s *enc) : m_enc(enc) {}

    /* 0x10001F10: byte count -> sample frames */
    virtual void OnData(unsigned char *data, int bytes)
    {
        m_enc->dataCb(m_enc->dataCtx, data, bytes / m_enc->frameBytes);
    }

    /* 0x10001F80 */
    virtual void OnError(int code, const char *msg)
    {
        m_enc->errCb(m_enc->errCtx, code, msg);
    }

private:
    TwcNeilsenEnc_s *m_enc;             /* +0x14 */
};

/* 0x10001240 (ILT 0x100010C8): default data callback */
static void DefaultDataCb(void *ctx, unsigned char *data, int numSamps)
{
    (void)ctx; (void)data;
    printf("TwcNeilsenEnc: Default data callback called with %d samples\n", numSamps);
}

/* 0x10001260 (ILT 0x100010A0): default error callback */
static void DefaultErrorCb(void *ctx, int code, const char *msg)
{
    (void)ctx;
    if (msg != NULL && strlen(msg) != 0) {
        if (code != 0)
            printf("TwcNeilsenEnc: Error Code: %d -- %s\n", code, msg);
        else
            printf("TwcNeilsenEnc: %s\n", msg);
    } else if (code != 0) {
        printf("TwcNeilsenEnc: Error Code: %d\n", code);
    }
}

extern "C" {

/* 0x10001210 */
BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
    (void)hinstDLL; (void)fdwReason; (void)lpvReserved;
    return TRUE;
}

/* @8  0x100012D0 */
struct TwcNeilsenEnc_s *TwcNielsenEnc_Init(void)
{
    TwcNeilsenEnc_s *enc = (TwcNeilsenEnc_s *)malloc(sizeof(TwcNeilsenEnc_s));
    memset(enc, 0, sizeof(TwcNeilsenEnc_s));
    enc->params = new CWatermarkParams();
    enc->auth = new CCheckDigitParams();
    enc->cb = new TwcNielsenEncCbClass(enc);
    TwcNielsenEnc_SetSid(enc, 9001, "OA", 1);
    TwcNielsenEnc_SetTime(enc, 1387584000);          /* 0x52B4DA00 = 2013-12-21 00:00:00 UTC */
    TwcNielsenEnc_SetNumChans(enc, 2);
    TwcNielsenEnc_SetSampleFormat(enc, TwcNielsenEnc_SampFmt_16);
    TwcNielsenEnc_SetEncOpts(enc, 3);
    TwcNielsenEnc_SetTimeCodeType(enc, 1);
    TwcNielsenEnc_SetDataCallback(enc, DefaultDataCb, enc);
    TwcNielsenEnc_SetErrorCallback(enc, DefaultErrorCb, enc);
    enc->params->SetParam0C(2);
    enc->params->SetSampleRate((short)48000);        /* stored as a 16-bit field (0xBB80) */
    enc->params->SetFinalDistribution(1);
    enc->params->SetParam14(0);
    enc->params->SetInsertionMode(1);
    return enc;
}

/* @14 0x10001490 */
void TwcNielsenEnc_SetNumChans(struct TwcNeilsenEnc_s *enc, int numChans)
{
    enc->params->SetNumChannels((short)numChans);
}

/* @4  0x100014B0 */
int TwcNielsenEnc_GetNumChans(struct TwcNeilsenEnc_s *enc)
{
    return enc->params->GetNumChannels();
}

/* @15 0x100014D0.  Any other format leaves bits uninitialised in the
 * original (/RTC fill 0xCCCCCCCC); kept as 0 here. */
void TwcNielsenEnc_SetSampleFormat(struct TwcNeilsenEnc_s *enc, TwcNielsenEnc_SampFmt fmt)
{
    int bits = 0;
    if (fmt == TwcNielsenEnc_SampFmt_16)
        bits = 16;
    else if (fmt == TwcNielsenEnc_SampFmt_32)
        bits = 32;
    enc->bytesPerSamp = bits / 8;
    enc->params->SetBitsPerSample((short)bits);
}

/* @11 0x10001570 */
void TwcNielsenEnc_SetEncOpts(struct TwcNeilsenEnc_s *enc, int opts)
{
    if (opts == 1)
        enc->params->SetEncodingOptions(1);
    else if (opts == 2)
        enc->params->SetEncodingOptions(2);
    else
        enc->params->SetEncodingOptions(3);
}

/* @2  0x100015D0 */
int TwcNielsenEnc_GetEncOpts(struct TwcNeilsenEnc_s *enc)
{
    switch (enc->params->GetEncodingOptions()) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    default: return 3;
    }
}

/* @16 0x10001650.  Copies exactly 3 bytes of check; the SDK takes the check
 * digits only if strlen == 2.  While started, the running SDK object is
 * re-authenticated. */
void TwcNielsenEnc_SetSid(struct TwcNeilsenEnc_s *enc, int sid, const char *check, int isFd)
{
    int i;
    enc->sid = (unsigned short)sid;
    for (i = 0; i < 3; i++)
        enc->check[i] = check[i];
    enc->auth->SetSid((short)enc->sid);
    enc->auth->SetCheckDigits(enc->check);
    enc->params->SetFinalDistribution(isFd != 0);
    if (enc->started)
        enc->api->Reauthenticate(enc->auth);
}

/* @5  0x10001700 */
void TwcNielsenEnc_GetSid(struct TwcNeilsenEnc_s *enc, int *sid, char *check, int *isFd)
{
    *sid = enc->sid;
    strcpy(check, enc->check);
    *isFd = enc->params->GetFinalDistribution() == 1;
}

/* @18 0x10001750 */
void TwcNielsenEnc_SetTimeCodeType(struct TwcNeilsenEnc_s *enc, int type)
{
    enc->auth->SetTimeCodeType(type);
    enc->params->SetTimeCodeType(type);
}

/* @7  0x10001790 */
int TwcNielsenEnc_GetTimeCodeType(struct TwcNeilsenEnc_s *enc)
{
    return enc->params->GetTimeCodeType();
}

/* @17 0x100017B0 */
void TwcNielsenEnc_SetTime(struct TwcNeilsenEnc_s *enc, int time)
{
    enc->auth->SetTime(time);
}

/* @6  0x100017D0 */
int TwcNielsenEnc_GetTime(struct TwcNeilsenEnc_s *enc)
{
    return enc->auth->GetTime();
}

/* @10 0x100017F0 */
void TwcNielsenEnc_SetDataCallback(struct TwcNeilsenEnc_s *enc, TwcNielsenEnc_DataCb cb, void *ctx)
{
    enc->dataCb = cb;
    enc->dataCtx = ctx;
}

/* @13 0x10001810 */
void TwcNielsenEnc_SetInsertionMode(struct TwcNeilsenEnc_s *enc, int mode)
{
    enc->params->SetInsertionMode(mode == 1);
}

/* @3  0x10001860 */
int TwcNielsenEnc_GetInsertionMode(struct TwcNeilsenEnc_s *enc)
{
    return enc->params->GetInsertionMode() == 1;
}

/* @12 0x100018A0 */
void TwcNielsenEnc_SetErrorCallback(struct TwcNeilsenEnc_s *enc, TwcNielsenEnc_ErrorCb cb, void *ctx)
{
    enc->errCb = cb;
    enc->errCtx = ctx;
}

/* @19 0x100018C0.  A new SDK object per Start; the previous one is not freed
 * (as in the original). */
void TwcNielsenEnc_Start(struct TwcNeilsenEnc_s *enc)
{
    enc->frameBytes = enc->bytesPerSamp * enc->params->GetNumChannels();
    enc->api = new CWatermarkAPI(enc->params, enc->auth, enc->cb, enc->reserved0, enc->reserved1);
    enc->api->Initialize();
    enc->started = 1;
}

/* @20 0x10001980 */
void TwcNielsenEnc_Stop(struct TwcNeilsenEnc_s *enc)
{
    if (enc->started)
        enc->started = 0;
}

/* @9  0x100019A0.  numSamps is in sample frames. */
void TwcNielsenEnc_Push(struct TwcNeilsenEnc_s *enc, void *buf, int numSamps)
{
    if (enc->started)
        enc->api->InputData(buf, enc->frameBytes * numSamps);
}

/* @1  0x100019D0 */
void TwcNielsenEnc_Dump(struct TwcNeilsenEnc_s *enc)
{
    int major, minor;
    char name[100];
    if (enc->started) {
        enc->api->GetAuthenticatorVersion(&major, &minor, NULL);
        enc->api->GetEngineName(name, 100);
        printf("Authenticator version:     %d.%d\n"
               "EngineName:                %s\n"
               "Valid:                     %d\n",
               major, minor, name, (unsigned char)enc->api->IsValid());
    }
}

} /* extern "C" */
