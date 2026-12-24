// I2MinMaxController.h - reconstructed from I2MinMaxController.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2MinMaxController\I2MinMaxController.h (PDB source list).
// Layout of CI2MinMaxController = PDB type (decomp_native/I2MinMaxController/I2MinMaxController.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2MinMaxController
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
    ~CI2MinMaxController();
    CI2MinMaxController();

    static int Register();

public:
    char *FieldName;
    int SequenceGroup;
    int Mode;
    float DataRange;
};
