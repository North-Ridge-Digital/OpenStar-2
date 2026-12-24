// I2SceneTransitionInfo.h - reconstructed from I2SceneTransitionInfo.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2SceneTransitionInfo\I2SceneTransitionInfo.h (PDB source list).
// Layout of CI2SceneTransitionInfo = PDB type (decomp_native/I2SceneTransitionInfo/I2SceneTransitionInfo.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2SceneTransitionInfo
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
    ~CI2SceneTransitionInfo();
    CI2SceneTransitionInfo();

    static int Register();

public:
    char *InitialPausePointName;
    int InitialOffsetFrames;
};
