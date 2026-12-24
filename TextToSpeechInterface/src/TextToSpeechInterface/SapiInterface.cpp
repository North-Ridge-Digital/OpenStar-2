// SapiInterface.cpp - SAPI 5 text-to-WAV conversion.
//
// Compiled with /clr like the original: in TextToSpeechInterface.dll every TWC function
// is IL (the native half, decomp_native/, holds only CRT/ATL startup and import thunks;
// CoCreateInstance, _wunlink and wcscpy_s have no native callers). Addresses below are
// IL method RVAs from `ilspycmd -il`; vtable slots are the byte offsets used by the
// original calli instructions.
#include "Stdafx.h"
#include "SapiInterface.h"

namespace   // ?A0x87b0a4a2 in the original metadata
{
    // IL field ?A0x87b0a4a2.STREAM_FORMAT at RVA 0x26004 (.data) = 0x12 = SPSF_16kHz16BitMono.
    // A writable (non-const) file-static in the original.
    SPSTREAMFORMAT STREAM_FORMAT = SPSF_16kHz16BitMono;

    // IL RVA 0x28e8: ?A0x87b0a4a2.FindVoice
    // Looks up a voice token whose "Name" attribute equals pszVoice.
    // NB: when no token matches, IEnumSpObjectTokens::Next returns S_FALSE, which is not
    // FAILED(), so the result stays Success with *pVoice == NULL and SAPI's default voice
    // is used silently. Success_UsedDefaultVoice is never produced (exact IL behaviour).
    SapiInterfaceStatus FindVoice(const wchar_t* pszVoice, ISpObjectToken** pVoice, long* pComErrorCode)
    {
        *pComErrorCode = 0;
        if (pszVoice == NULL || *pszVoice == L'\0')
            return Success;

        wchar_t reqAttribs[512];                                // $ArrayType$$$BY0CAA@_W
        wcscpy_s(reqAttribs, 512, L"Name=");                    // string at RVA 0x6C50
        wcscat_s(reqAttribs, 512, pszVoice);

        SapiInterfaceStatus result = Success;
        IEnumSpObjectTokens* pEnum = NULL;
        HRESULT hr;
        try
        {
            // SPCAT_VOICES = L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Voices" (RVA 0x6BE8)
            hr = SpEnumTokens(SPCAT_VOICES, reqAttribs, NULL, &pEnum);
            if (SUCCEEDED(hr))
            {
                hr = pEnum->Next(1, pVoice, NULL);              // vtbl +0x0C
                if (FAILED(hr))
                {
                    *pComErrorCode = hr;
                    result = Error_NextVoice;
                }
            }
            else
            {
                *pComErrorCode = hr;
                result = Error_EnumVoices;
            }
        }
        catch (...)
        {
            // swallowed; result unchanged
        }

        if (pEnum != NULL)
            pEnum->Release();
        return result;
    }
}

// IL RVA 0x2d38: MakeTextToSpeechAudioFile
// Sequence: CoCreateInstance(SpVoice, CLSCTX_ALL) -> SetRate -> SetVolume -> FindVoice/SetVoice
// -> CSpStreamFormat::AssignFormat(SPSF_16kHz16BitMono) -> SPBindToFile(SPFM_CREATE_ALWAYS,
// SPFEI_ALL_EVENTS) -> SetOutput(stream, TRUE) -> Speak(text, SPF_DEFAULT, NULL) [synchronous,
// XML auto-detect] -> ISpStream::Close. On any negative status the half-written file is deleted.
SapiInterfaceStatus MakeTextToSpeechAudioFile(int rate, int volume, const wchar_t* pszVoice,
                                              const wchar_t* pszText, const wchar_t* pszOutputFile,
                                              long* pComErrorCode)
{
    ISpVoice* pVoice = NULL;
    ISpStream* pStream = NULL;
    ISpObjectToken* pToken = NULL;
    SapiInterfaceStatus status = Success;
    HRESULT hr = S_OK;

    try
    {
        hr = CoCreateInstance(CLSID_SpVoice, NULL, CLSCTX_ALL, IID_ISpVoice, (void**)&pVoice);  // 23u
        if (FAILED(hr))
        {
            *pComErrorCode = hr;
            return Error_CoCreateInstance;
        }

        hr = pVoice->SetRate(rate);                                      // vtbl +0x70
        if (FAILED(hr))
        {
            *pComErrorCode = hr;
            status = Error_SetRate;
        }
        else
        {
            hr = pVoice->SetVolume((USHORT)volume);                      // vtbl +0x78
            if (FAILED(hr))
            {
                *pComErrorCode = hr;
                status = Error_SetVolume;
            }
            else
            {
                // A FindVoice error status is kept even if everything below succeeds, so the
                // WAV is then deleted at the end (exact IL behaviour).
                status = FindVoice(pszVoice, &pToken, pComErrorCode);
                if (pToken != NULL)
                {
                    hr = pVoice->SetVoice(pToken);                       // vtbl +0x48
                    if (FAILED(hr))
                    {
                        *pComErrorCode = hr;
                        status = Error_SetVoice;
                    }
                }

                CSpStreamFormat format;
                hr = format.AssignFormat(STREAM_FORMAT);
                if (FAILED(hr))
                {
                    *pComErrorCode = hr;
                    status = Error_AssignFormat;
                }
                else
                {
                    const WAVEFORMATEX* pWaveFormatEx = format.WaveFormatExPtr();
                    hr = SPBindToFile(pszOutputFile, SPFM_CREATE_ALWAYS, &pStream,
                                      &format.FormatId(), pWaveFormatEx, SPFEI_ALL_EVENTS);
                    if (FAILED(hr))
                    {
                        *pComErrorCode = hr;
                        status = Error_BindToFile;
                    }
                    else
                    {
                        hr = pVoice->SetOutput(pStream, TRUE);           // vtbl +0x34
                        if (FAILED(hr))
                        {
                            *pComErrorCode = hr;
                            status = Error_SetOutput;
                        }
                        else
                        {
                            hr = pVoice->Speak(pszText, SPF_DEFAULT, NULL);  // vtbl +0x50, flags 0
                            if (FAILED(hr))
                            {
                                *pComErrorCode = hr;
                                status = Error_Speak;
                            }
                        }
                    }
                }
            }
        }
    }
    catch (...)
    {
        *pComErrorCode = hr;
        status = Error_Other;
    }

    if (pStream != NULL)
    {
        pStream->Close();                                                // ISpStream vtbl +0x48
        pStream->Release();
        if (status < Success)
            _wunlink(pszOutputFile);
    }
    if (pToken != NULL)
        pToken->Release();
    if (pVoice != NULL)
        pVoice->Release();
    return status;
}
