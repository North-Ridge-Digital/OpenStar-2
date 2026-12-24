// TextToSpeechInterface.cpp - Synthesizer::TextToAudioFile.
#include "Stdafx.h"
#include <vcclr.h>
#include "SapiInterface.h"
#include "TextToSpeechInterface.h"

namespace TextToSpeechInterface
{
    // IL RVA 0x32b0 (code size 0x19d). Pins the three strings (PtrToStringChars), calls the
    // native helper and maps SapiInterfaceStatus to a TextToSpeechResult. Message texts are
    // the original ldstr literals; String::Format(string, object) with the boxed HRESULT.
    TextToSpeechResult^ Synthesizer::TextToAudioFile(int rate, int volume, String^ voice, String^ text,
                                                     String^ outputFile)
    {
        pin_ptr<const wchar_t> pszVoice = PtrToStringChars(voice);
        pin_ptr<const wchar_t> pszText = PtrToStringChars(text);
        pin_ptr<const wchar_t> pszOutputFile = PtrToStringChars(outputFile);

        long comErrorCode = 0;
        SapiInterfaceStatus status = MakeTextToSpeechAudioFile(rate, volume, pszVoice, pszText,
                                                               pszOutputFile, &comErrorCode);
        bool success = false;
        String^ logMessage = "Unknown result";
        switch (status)
        {
        case Success:
            success = true;
            logMessage = "";
            break;
        case Success_UsedDefaultVoice:
            success = true;
            logMessage = String::Format("The default voice was used for text-to-speech conversion. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_CoCreateInstance:
            logMessage = String::Format("Error in CoCreateInstance call. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_Speak:
            logMessage = String::Format("Error in Speak call. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_SetRate:
            logMessage = String::Format("Error in SetRate call. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_SetVolume:
            logMessage = String::Format("Error in SetVolume call. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_AssignFormat:
            logMessage = String::Format("Error in AssignFormat call. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_BindToFile:
            logMessage = String::Format("Error in BindToFile call. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_SetOutput:
            logMessage = String::Format("Error in SetOutput call. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_Other:
            logMessage = String::Format("Other error. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_EnumVoices:
            logMessage = String::Format("Error in SpEnumTokens. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_NextVoice:
            logMessage = String::Format("Error in Next. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        case Error_SetVoice:
            logMessage = String::Format("Error in SetVoice. (HRESULT=0x{0:X8})", comErrorCode);
            break;
        }
        return gcnew TextToSpeechResult(success, logMessage);
    }
}
