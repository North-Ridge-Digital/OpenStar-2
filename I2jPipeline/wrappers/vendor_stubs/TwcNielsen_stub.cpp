/* TwcNielsenApi vendor stub -- NOT Nielsen code.  Out-of-line members of the
 * boundary classes in wrappers/TwcNielsenApi/NielsenSdkBoundary.h, so that the
 * TWC wrapper can be built and its exports and behaviour tested without the
 * Nielsen Watermark SDK.  Constructors reproduce the field initialisation seen
 * at the given addresses (needed for the Get* exports to return the original
 * values); the watermarking engine itself is absent: Initialize/InputData/
 * Reauthenticate fail and no data callback is ever made.
 */
#include <string.h>
#include "../TwcNielsenApi/NielsenSdkBoundary.h"

CListElement::CListElement() : m_prev(0), m_next(0), m_lock(0) {}       /* 0x100022A0 (lock object omitted) */
CListElement::~CListElement() {}

IWatermarkCallback::IWatermarkCallback() : m_flag10(true), m_flag11(true) {} /* 0x10001E40 */
IWatermarkCallback::~IWatermarkCallback() {}

CWatermarkParams::CWatermarkParams()                                     /* 0x100026B0 */
    : m_param04(3), m_numChannels(0), m_bitsPerSample(0), m_param0C(3), m_sampleRate(0),
      m_param14(0), m_encOpts(0), m_insertionMode(0), m_timeCodeType(3), m_finalDist(2),
      m_param28(4) {}
CWatermarkParams::~CWatermarkParams() {}

CCheckDigitParams::CCheckDigitParams()                                   /* 0x100024C0 */
    : m_type(0), m_sid(0), m_time(0), m_timeCodeType(0)
{
    memset(m_check, 0, sizeof m_check);
}
CCheckDigitParams::~CCheckDigitParams() {}

void CCheckDigitParams::SetCheckDigits(const char *s)                    /* 0x10002530 */
{
    if (s != 0 && strlen(s) == 2)
        strcpy(m_check, s);
}

CWatermarkAPI::CWatermarkAPI(CWatermarkParams *, CCheckDigitParams *, IWatermarkCallback *cb,
                             void *, void *)
{
    memset(m_body, 0, sizeof m_body);
    memset(m_tail, 0, sizeof m_tail);
    m_nielsen_cb = cb;
    m_nielsen_inited = 0;
    m_error = 1;
}
#ifdef TWC_NIELSEN_NOOP_ENGINE
/* Functional drop-in: same wrapper/API answers, watermarking disabled.  The
 * PCM handed to InputData is passed back unchanged through the wrapper's
 * data callback (as the SDK does with its watermarked output), so audio
 * keeps flowing downstream without any mark being inserted. */
int  CWatermarkAPI::Initialize() { m_nielsen_inited = 1; m_error = 0; return 0; }
int  CWatermarkAPI::InputData(void *buf, int bytes)
{
    if (!m_nielsen_inited) return -1007;
    if (m_nielsen_cb != 0 && buf != 0 && bytes > 0)
        m_nielsen_cb->OnData((unsigned char *)buf, bytes);   /* unmodified PCM */
    return 0;
}
int  CWatermarkAPI::Reauthenticate(CCheckDigitParams *) { return m_nielsen_inited ? 0 : -1006; }
#else
int  CWatermarkAPI::Initialize() { return -1006; }
int  CWatermarkAPI::InputData(void *, int) { return -1007; }
int  CWatermarkAPI::Reauthenticate(CCheckDigitParams *) { return -1006; }
#endif
int  CWatermarkAPI::GetAuthenticatorVersion(int *major, int *minor, int *build)
{
    if (major) *major = 0;
    if (minor) *minor = 0;
    if (build) *build = 0;
    return 0;
}
void CWatermarkAPI::GetEngineName(char *buf, int size)
{
    if (buf != 0 && size > 0)
        buf[0] = 0;
}
