// I2Image.h - reconstructed from I2Image.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Image\I2Image.h (PDB source list).
// Layout of CI2Image = PDB type (decomp_native/I2Image/I2Image.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2Image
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
    ~CI2Image();
    CI2Image();

    static int Register();

public:
    };
    
    /* ordinal 44, size 8 */
    struct $983F061E0B702DD8AE0B4B955735A6A3
    {
    unsigned int Lo;
    int Hi;
};
