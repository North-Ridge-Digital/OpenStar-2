/* NielsenSdkBoundary.h -- the part of the Nielsen Watermark SDK (C++) that the
 * TWC wrapper touches, reconstructed as a LAYOUT AND CALL BOUNDARY only.
 *
 * This is not the vendor header.  In a real build define
 * TWC_HAVE_NIELSEN_SDK and use the SDK headers instead (TwcNielsenApi.cpp).
 * Class names come from the RTTI type descriptors in TwcNielsenApi.dll
 * (CWatermarkParams, CCheckDigitParams, IWatermarkCallback, CListElement, ...);
 * method names are INFERRED (no symbols) and chosen from the fields they touch
 * and from the SDK's own diagnostic strings.  Offsets are from the code at the
 * addresses given; every accessor body below is exactly the field access
 * performed by the vendor code at that address (Debug build: none inlined).
 *
 * Vendor code in the DLL (not reconstructed): everything outside
 * 0x10001000-0x10001A8A / 0x10001D00-0x10002030, i.e. the CNielsenEncoderAPI /
 * CNaes2HFWatermarkAPI engines, CSidTicAuthenticator, CSidCheckdigits,
 * CMultiEngineCallback, CNmrEvent, CLinkedList, the
 * Nielsen::WatermarkSDK::CoreLib::CriticalSection, WS2_32 socket logging
 * (C:\Program Files\Nielsen Media Research\Nielsen Watermark\log\SocketLog.txt)
 * and the static MSVC 2010 CRT.
 */
#ifndef NIELSEN_SDK_BOUNDARY_H
#define NIELSEN_SDK_BOUNDARY_H

/* CListElement: base of every list-linked SDK object.  ctor 0x100022A0 sets
 * vftable, +4 = +8 = 0, +0xC = new CriticalSection (0x1C bytes).  dtor 0x10002320. */
class CListElement {
public:
    CListElement();
    virtual ~CListElement();
private:
    void *m_prev;          /* +0x04  INFERRED */
    void *m_next;          /* +0x08  INFERRED */
    void *m_lock;          /* +0x0C  Nielsen::WatermarkSDK::CoreLib::CriticalSection* */
};

/* IWatermarkCallback: ctor 0x10001E40 (+0x10 = +0x11 = 1), vftable 0x1011ACB0
 * = { dtor 0x10001E90, _purecall, _purecall }. */
class IWatermarkCallback : public CListElement {
public:
    IWatermarkCallback();
    virtual ~IWatermarkCallback();
    virtual void OnData(unsigned char *data, int bytes) = 0;        /* slot 1, INFERRED name */
    virtual void OnError(int code, const char *msg) = 0;            /* slot 2, INFERRED name */
private:
    bool m_flag10;         /* +0x10 = 1 */
    bool m_flag11;         /* +0x11 = 1 */
};

/* CWatermarkParams (0x2C bytes): ctor 0x100026B0. */
class CWatermarkParams {
public:
    CWatermarkParams();                                              /* 0x100026B0 */
    virtual ~CWatermarkParams();
    void  SetNumChannels(short n)     { m_numChannels = n; }        /* 0x10002060 word +0x08 */
    short GetNumChannels()            { return m_numChannels; }     /* 0x10002090 */
    void  SetBitsPerSample(short n)   { m_bitsPerSample = n; }      /* 0x100020B0 word +0x0A */
    void  SetParam0C(int v)           { m_param0C = v; }            /* 0x10001D00 +0x0C */
    void  SetSampleRate(short r)      { m_sampleRate = r; }         /* 0x10001D30 word +0x10 */
    void  SetParam14(int v)           { m_param14 = v; }            /* 0x10001D90 +0x14 */
    void  SetEncodingOptions(int v)   { m_encOpts = v; }            /* 0x100020E0 +0x18 */
    int   GetEncodingOptions()        { return m_encOpts; }         /* 0x10002110 */
    void  SetInsertionMode(int v)     { m_insertionMode = v; }      /* 0x10001DC0 +0x1C */
    int   GetInsertionMode()          { return m_insertionMode; }   /* 0x10002250 */
    void  SetTimeCodeType(int v)      { m_timeCodeType = v; }       /* 0x100021B0 +0x20 */
    int   GetTimeCodeType()           { return m_timeCodeType; }    /* 0x100021E0 */
    void  SetFinalDistribution(int v) { m_finalDist = v; }          /* 0x10001D60 +0x24 */
    int   GetFinalDistribution()      { return m_finalDist; }       /* 0x10002160 */
private:
    int   m_param04;        /* +0x04 = 3 */
    short m_numChannels;    /* +0x08 = 0 (dword write in ctor) */
    short m_bitsPerSample;  /* +0x0A */
    int   m_param0C;        /* +0x0C = 3 */
    short m_sampleRate;     /* +0x10 = 0 */
    int   m_param14;        /* +0x14 = 0 */
    int   m_encOpts;        /* +0x18 */
    int   m_insertionMode;  /* +0x1C */
    int   m_timeCodeType;   /* +0x20 = 3 */
    int   m_finalDist;      /* +0x24 = 2 */
    int   m_param28;        /* +0x28 = 4 */
};

/* CCheckDigitParams (0x18 bytes): ctor 0x100024C0. */
class CCheckDigitParams {
public:
    CCheckDigitParams();                                             /* 0x100024C0 */
    virtual ~CCheckDigitParams();
    void SetSid(short sid)            { m_sid = sid; }              /* 0x10002130 word +0x08 */
    void SetCheckDigits(const char *s);                              /* 0x10002530: copies only if strlen(s)==2, to +0x0A */
    void SetTime(int t)               { m_time = t; }               /* 0x10002200 +0x10 */
    int  GetTime()                    { return m_time; }            /* 0x10002230 */
    void SetTimeCodeType(int v)       { m_timeCodeType = v; }       /* 0x10002180 +0x14 */
private:
    int   m_type;           /* +0x04 = 0 */
    short m_sid;            /* +0x08 = 0 */
    char  m_check[3];       /* +0x0A, +0x0C = 0 */
    int   m_time;           /* +0x10 = 0 */
    int   m_timeCodeType;   /* +0x14 = 0 */
};

/* Top-level SDK facade (0x48 bytes, not polymorphic: no vftable store in its
 * ctor).  INFERRED class name; diagnostics are prefixed "WatermarkAPI:" /
 * "Watermark API:". */
class CWatermarkAPI {
public:
    CWatermarkAPI(CWatermarkParams *params, CCheckDigitParams *auth,
                  IWatermarkCallback *cb, void *reserved0, void *reserved1); /* 0x10003FE0 */
    int  Initialize();                                    /* 0x100031D0 "Failed to initialize watermark engine." */
    int  InputData(void *buf, int bytes);                 /* 0x10003AC0 "Attempt to InputData without initializing." */
    int  Reauthenticate(CCheckDigitParams *auth);         /* 0x10003DD0 */
    int  GetAuthenticatorVersion(int *major, int *minor, int *build); /* 0x10002AF0 */
    void GetEngineName(char *buf, int size);              /* 0x10002BE0 */
    bool IsValid() { return m_error == 0; }               /* 0x10002270: byte +0x34 == 0 */
private:
    unsigned char m_body[0x34];
    unsigned char m_error;  /* +0x34 */
    unsigned char m_tail[0x48 - 0x35];
    /* Functional no-op build only (TWC_NIELSEN_NOOP_ENGINE): the callback the
     * wrapper's Push() waters and hands back; the engine never writes marks. */
    IWatermarkCallback *m_nielsen_cb;
    int m_nielsen_inited;
};

#endif /* NIELSEN_SDK_BOUNDARY_H */
