// TextToSpeechInterface.h - managed surface of TextToSpeechInterface.dll.
// Exact shape from the original metadata (ilspycmd -il, classes at the end of the module).
#pragma once

using namespace System;

namespace TextToSpeechInterface
{
    // IL: public auto ansi beforefieldinit TextToSpeechInterface.TextToSpeechResult
    public ref class TextToSpeechResult
    {
    public:
        bool Success;
        String^ LogMessage;

        // IL RVA 0x3258
        TextToSpeechResult(bool success, String^ logMessage)
        {
            Success = success;
            LogMessage = logMessage;
        }
    };

    // IL: public auto ansi beforefieldinit TextToSpeechInterface.Synthesizer implements IDisposable
    public ref class Synthesizer
    {
    public:
        Synthesizer() {}                 // IL RVA 0x327c

        TextToSpeechResult^ TextToAudioFile(int rate, int volume, String^ voice, String^ text,
                                            String^ outputFile);   // IL RVA 0x32b0

    private:
        ~Synthesizer() {}                // IL RVA 0x32a0 (empty)
        !Synthesizer() {}                // IL RVA 0x3290 (empty)
    };
}
