// I2MovieClip.h - reconstructed from I2MovieClip.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2MovieClip\I2MovieClip.h (PDB source list).
// Layout of CI2MovieClip = PDB type (decomp_native/I2MovieClip/I2MovieClip.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2MovieClip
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
    ~CI2MovieClip();
    CI2MovieClip();

    static int Register();

public:
    char *MovieContainer;
    char *PausePointName;
    float InitialDelay;
};
