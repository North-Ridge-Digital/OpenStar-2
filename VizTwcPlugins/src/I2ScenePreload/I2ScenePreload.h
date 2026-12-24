// I2ScenePreload.h - reconstructed from I2ScenePreload.evp (the 3D Crew's i2 7.4.1.19905 plugin build, VC9; new in 7.4.x, absent from the 7.1.0 unit) and its PDB.
// Original: d:\buildsrc\tags\7.4.1-release\viz-plugins\I2ScenePreload\I2ScenePreload.h (PDB source list).
// Layout of CI2ScenePreload = PDB type (decomp_native/I2ScenePreload/I2ScenePreload.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2ScenePreload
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
    ~CI2ScenePreload();
    CI2ScenePreload();

    static int Register();

public:
    bool UseStartTime;
};
