// SapiInterface.h - native SAPI 5 helper used by TextToSpeechInterface::Synthesizer.
//
// Reconstructed from the IL of TextToSpeechInterface.dll (i2 7.1.0.19781,
// sha256 f9dfd02d...43e2). The file name is INFERRED (no PDB); the enum and the
// function signature are exact (IL metadata: enum SapiInterfaceStatus,
// <Module>::MakeTextToSpeechAudioFile).
#pragma once

#include <windows.h>

// IL: internal enum SapiInterfaceStatus (native enum, emitted into metadata).
enum SapiInterfaceStatus
{
    Success = 0,
    Success_UsedDefaultVoice = 1,   // never returned by MakeTextToSpeechAudioFile (see SapiInterface.cpp)
    Error_CoCreateInstance = -1,
    Error_Speak = -2,
    Error_SetRate = -3,
    Error_SetVolume = -4,
    Error_AssignFormat = -5,
    Error_BindToFile = -6,
    Error_SetOutput = -7,
    Error_Other = -8,
    Error_EnumVoices = -9,
    Error_NextVoice = -10,
    Error_SetVoice = -11
};

// IL RVA 0x2d38: <Module>::MakeTextToSpeechAudioFile(int32, int32, char const*, char const*,
//                char const*, int32 modopt(IsLong)*)
SapiInterfaceStatus MakeTextToSpeechAudioFile(int rate, int volume, const wchar_t* pszVoice,
                                              const wchar_t* pszText, const wchar_t* pszOutputFile,
                                              long* pComErrorCode);
