// I2PausePointController.h - reconstructed from I2PausePointController.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2PausePointController\I2PausePointController.h (PDB source list).
// Layout of CI2PausePointController = PDB type (decomp_native/I2PausePointController/I2PausePointController.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2PausePointController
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
    ~CI2PausePointController();
    CI2PausePointController();

    static int Register();

public:
    char *Name;
    char *FieldName;
    bool Advanced;
    int TotalDurationOffset;
};
