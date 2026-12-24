// I2ExternalImage.h - reconstructed from I2ExternalImage.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2ExternalImage\I2ExternalImage.h (PDB source list).
// Layout of CI2ExternalImage = PDB type (decomp_native/I2ExternalImage/I2ExternalImage.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2ExternalImage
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
    ~CI2ExternalImage();
    CI2ExternalImage();

    static int Register();

public:
    int MaxWidth;
    int MaxHeight;
    int MinWidth;
    int MinHeight;
};
