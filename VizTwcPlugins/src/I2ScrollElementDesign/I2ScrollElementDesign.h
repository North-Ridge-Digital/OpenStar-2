// I2ScrollElementDesign.h - reconstructed from I2ScrollElementDesign.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2ScrollElementDesign\I2ScrollElementDesign.h (PDB source list).
// Layout of CI2ScrollElementDesign = PDB type (decomp_native/I2ScrollElementDesign/I2ScrollElementDesign.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2ScrollElementDesign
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
    ~CI2ScrollElementDesign();
    CI2ScrollElementDesign();

    static int Register();

public:
    char *DataTableContainer;
};
