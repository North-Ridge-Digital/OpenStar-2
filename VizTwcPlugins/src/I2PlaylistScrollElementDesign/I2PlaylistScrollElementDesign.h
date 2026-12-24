// I2PlaylistScrollElementDesign.h - reconstructed from I2PlaylistScrollElementDesign.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2PlaylistScrollElementDesign\I2PlaylistScrollElementDesign.h (PDB source list).
// Layout of CI2PlaylistScrollElementDesign = PDB type (decomp_native/I2PlaylistScrollElementDesign/I2PlaylistScrollElementDesign.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2PlaylistScrollElementDesign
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
    ~CI2PlaylistScrollElementDesign();
    CI2PlaylistScrollElementDesign();

    static int Register();

public:
    char *TargetScrollerContainer;
};
