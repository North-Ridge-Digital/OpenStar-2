// I2Audio.cpp - reconstructed from I2Audio.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Audio\I2Audio.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2Audio/.
#include "I2Audio.h"
#include <new>

// 0x10004010
char const * const CI2Audio::PLUGIN_NAME = "I2Audio";

// 0x10004014
char const * const CI2Audio::PLUGIN_FOLDER = "I2";

// 0x10004018
char const * const CI2Audio::PLUGIN_INFO =
    "                                   I2Audio\n"
    "\n"
    "Purpose:\n"
    "\tThe I2Audio plugin is used to play a data point\222s audio during a pause\n"
    "\tpoint.  A data point has audio if the data type ends with 'Audio'.  \n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2Audio plugin can be placed anywhere in the scene tree.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tCreate an audio track in the stage using the Setup -> Audio menu to \n"
    "\tcreate the track and two volume keyframes.\n"
    "\tMove the newly created audio track to a director with no stop or pause\n"
    "\tpoints.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tData Point Container: A data point container with an audio data type.\n"
    "\t\n"
    "\tPause Point Name: The name of a pause point in the default director \n"
    "\twhere the audio will be played.\n"
    "\t\n"
    "\tAudio Track: The track number created above.\n"
    "\t\n"
    "\tInitial Delay (frames): The amount of silence after the pause point \n"
    "\tstarts before playing the audio.\n"
    "\t\n"
    "\tExtra Lead Out (frames): The amount of silence after playing the audio\n"
    "\tbefore the pause point will end.\n"
    "\t\n"
    "\tAudio Level: The volume of the audio clip; 0.0 is silence, 1.0 is full\n"
    "\tvolume.\n"
    "\t\n"
    "\tAudio Balance: The balance of the audio clip; 0.0 is center, -1.0 is \n"
    "\tfull right, 1.0 is full left.\n"
    "\t\n"
    "\tAdvanced: Advanced options typically used when playing back music clips\n"
    "   (non-vocal clips).\n"
    "\t\n"
    "\tInputAudioMix: (Advanced) The volume of the STAR input audio when this\n"
    "\n"
    "   clip is playing; 0.2 (20%) is default meaning this clip plays at 0.8 \n"
    "\t(80%) volume.\n"
    "\t\n"
    "\tAllowClipTruncate: (Advanced) Enabling this setting forces the first\n"
    "   audio clip that is found to be selected for playback and this clip will\n"
    "   be added to the scene regardless of its duration! This means that the\n"
    "   audio clip will be truncated (i.e. it will end early) if it is longer\n"
    "   than the scene duration. This is typically only used for music clips as\n"
    "\tending a vocal clip early would not sound correct.\n"
    "\n"
    "\n"
    "Errors:\n"
    "\tmissing Data Point Container value: \n"
    "\t\tA container needs to be dragged to the 'Data Point Container' \n"
    "\t\tparameter.\n"
    "\n"
    "\tData Point Container is not an I2DataPoint: \n"
    "\t\tThe container dragged to the 'Data Point Container' does not \n"
    "\t\thave an I2DataPoint plugin.\n"
    "\n"
    "\tPoint Container value is not a data reference: \n"
    "\t\tThe container dragged to the 'Data Point Container' is not a \n"
    "\t\tvalid I2DataPoint. Fix any errors for the I2DataPoint.\n"
    "\n"
    "\tData Point Container value is not an Audio data reference: \n"
    "\t\tThe data type in the DataObject of the 'Data Pointer \n"
    "\t\tContainer' must with Audio (For example use LocalObsAudio \n"
    "\t\tinstead of LocalObs).\n"
    "\n"
    "\tPause Point Name is empty: \n"
    "\t\tThe 'Pause Point Name' paramter is not set.\n";

// 0x100018b0 public: void __thiscall CI2Audio::OnUpdateUI(void)
void CI2Audio::OnUpdateUI()
{
    // Mode radio: 0 Vocal Local, 1 Vocal Cue, 2 Audio List, 3 Text To Speech (see Register).
    if (Mode == 0 || Mode == 3)
        evSendGuiParameterShow("DataPointContainer", 1);
    else
        evSendGuiParameterShow("DataPointContainer", 0);
    evSendGuiParameterShow("Description", Mode > 0);
    evSendGuiParameterShow("WhenToEndIntro", WhenToStart == 0);
    evSendGuiParameterShow("WhenToEndPause", WhenToStart == 1);
    evSendGuiParameterShow("PausePointName", WhenToStart == 1);
    // Hex-Rays: a two-case switch on WhenToStart (no default).
    switch (WhenToStart)
    {
    case 0:     // Frame 0
        evSendGuiParameterShow("EndPointName", WhenToEndIntro == 0);
        evSendGuiParameterShow("IncludeTransitionAfter", WhenToEndIntro == 0);
        break;
    case 1:     // At Pause
        evSendGuiParameterShow("EndPointName", WhenToEndPause == 1);
        evSendGuiParameterShow("IncludeTransitionAfter", 1);
        break;
    }
    evSendGuiParameterShow("InputAudioMix", Advanced);
    evSendGuiParameterShow("AllowClipTruncate", Advanced);
    evSendGuiParameterShow("TTSAudioDirector", Mode == 3);
}

// 0x10001a30 public: void __thiscall CI2Audio::OnChanged(int)
void CI2Audio::OnChanged(int iVarID)
{
}

// 0x10001a40 public: void __thiscall CI2Audio::OnCommand(int)
void CI2Audio::OnCommand(int nID)
{
}

// 0x10001a50 public: void __thiscall CI2Audio::OnExecPerField(void)
void CI2Audio::OnExecPerField()
{
}

// 0x10001a60 public: void __thiscall CI2Audio::OnSave(void)
void CI2Audio::OnSave()
{
}

// 0x10001a70 public: __thiscall CI2Audio::~CI2Audio(void)
CI2Audio::~CI2Audio()
{
}

// 0x10001a80 public: __thiscall CI2Audio::CI2Audio(void)
CI2Audio::CI2Audio()
{
}

// 0x10001a90 public: static int __cdecl CI2Audio::Register(void)
int CI2Audio::Register()
{
  const char *whenToStopIntro[3];
  const char *clipType[5];
  const char *whenToStart[3];
  const char *whenToStopPause[3];

  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  clipType[0] = "Vocal Local";
  clipType[1] = "Vocal Cue";
  clipType[2] = "Audio List";
  clipType[3] = "Text To Speech";
  clipType[4] = NULL;
  evRegisterParameterRadio("Mode", "Mode", 0, clipType);
  whenToStart[0] = "Frame 0";
  whenToStart[1] = "At Pause";
  whenToStart[2] = NULL;
  evRegisterParameterRadio("WhenToStart", "When To Start", 1, whenToStart);
  whenToStopIntro[0] = "Until Pause Point";
  whenToStopIntro[1] = "Until End";
  whenToStopIntro[2] = NULL;
  evRegisterParameterRadio("WhenToEndIntro", "Play", 0, whenToStopIntro);
  whenToStopPause[0] = "During Pause Point";
  whenToStopPause[1] = "For Multiple Pause Points";
  whenToStopPause[2] = NULL;
  evRegisterParameterRadio("WhenToEndPause", "Play", 0, whenToStopPause);
  evRegisterParameterContainer("DataPointContainer", "Data Point Container", (char *)"");
  evRegisterParameterString("PausePointName", "Pause Point (Start)", "", 24, 32, "");
  evRegisterParameterString("EndPointName", "Pause Point (End)", "", 24, 32, "");
  evRegisterParameterBool("IncludeTransitionAfter", "Include Transition After Pause", false);
  evRegisterParameterInt("AudioTrack", "Audio Track", 1, 1, 16);
  evRegisterParameterInt("InitialDelayFrames", "Inital Delay (frames)", 0, -1800, 1800);
  evRegisterParameterInt("ExtraLeadOutFrames", "Extra Lead Out (frames)", 0, -1800, 1800);
  evRegisterParameterFloat("AudioLevel", "Audio Level", 1.0, 0.0, 1.0);
  evRegisterParameterFloat("AudioBalance", "Audio Balance", 0.0, -1.0, 1.0);
  evRegisterParameterString("Description", "Description", "", 64, 256, "");
  evRegisterParameterBool("Advanced", "Advanced Options", false);
  evRegisterParameterFloat("InputAudioMix", "Background Audio Mix", 0.2, 0.0, 1.0);
  evRegisterParameterBool("AllowClipTruncate", "Allow Clip To Be Truncated (Music Clips Only)", false);
  evRegisterParameterString("TTSAudioDirector", "TTS Audio Director", "", 32, 32, "");
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(72);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001d60 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2Audio*>(pData)->OnSave();
}

// 0x10001d80 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2Audio*>(pData)->OnUpdateUI();
}

// 0x10001da0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2Audio*>(pData)->OnChanged(iVarID);
}

// 0x10001dc0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2Audio*>(pData)->OnCommand(nID);
}

// 0x10001de0 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2Audio*>(pData)->OnExecPerField();
}

// 0x10001e00 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2Audio*>(pData)->~CI2Audio();
}

// 0x10001e20 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2Audio;
}

// 0x10001e40 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2Audio::Register();
}
