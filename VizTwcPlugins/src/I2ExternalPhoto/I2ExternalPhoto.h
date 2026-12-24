// I2ExternalPhoto.h - reconstructed from I2ExternalPhoto.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2ExternalPhoto\I2ExternalPhoto.h (PDB source list).
// Layout of CI2ExternalPhoto = PDB type (decomp_native/I2ExternalPhoto/I2ExternalPhoto.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2ExternalPhoto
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
    ~CI2ExternalPhoto();
    CI2ExternalPhoto();

    static int Register();

public:
    int MaxWidth;
    int MaxHeight;
    int MinWidth;
    int MinHeight;
};
