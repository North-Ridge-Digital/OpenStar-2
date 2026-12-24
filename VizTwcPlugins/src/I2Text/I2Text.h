// I2Text.h - reconstructed from I2Text.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Text\I2Text.h (PDB source list).
// Layout of CI2Text = PDB type (decomp_native/I2Text/I2Text.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2Text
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
    ~CI2Text();
    CI2Text();

    static int Register();

public:
    bool allowNewLine;
};
