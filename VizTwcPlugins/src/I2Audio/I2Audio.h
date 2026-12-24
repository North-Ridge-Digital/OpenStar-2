// I2Audio.h - reconstructed from I2Audio.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Audio\I2Audio.h (PDB source list).
// Layout of CI2Audio = PDB type (decomp_native/I2Audio/I2Audio.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2Audio
{
public:
    static char const * const PLUGIN_NAME;
    static char const * const PLUGIN_FOLDER;
    static char const * const PLUGIN_INFO;

    void OnUpdateUI();
    void OnChanged(int iVarID);
    void OnCommand(int nID);
    void OnExecPerField();
    void OnSave();
    ~CI2Audio();
    CI2Audio();

    static int Register();

public:
    int Mode;
    int WhenToStart;
    int WhenToEndIntro;
    int WhenToEndPause;
    char *DataPointContainer;
    char *StartPointName;
    char *EndPointName;
    bool IncludeTransitionAfter;
    int AudioTrack;
    // PDB types these two as float although Register declares them with evRegisterParameterInt
    // ("InitialDelayFrames", "ExtraLeadOutFrames"): Viz writes an int into a float slot. Kept as
    // in the original; nothing in this plugin reads them (the i2 controller reads the scene).
    float InitialDelay;
    float ExtraLeadOut;
    float AudioLevel;
    float AudioBalance;
    char *Description;
    bool Advanced;
    float InputAudioMix;
    bool AllowClipTruncate;
    char *TTSAudioDirector;
};
