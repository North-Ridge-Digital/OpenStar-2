// I2DataWriter.h - reconstructed from I2DataWriter.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2DataWriter\I2DataWriter.h (PDB source list).
// Layout of CI2DataWriter = PDB type (decomp_native/I2DataWriter/I2DataWriter.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2DataWriter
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
    ~CI2DataWriter();
    CI2DataWriter();

    static int Register();

public:
    char *SourceDataType;
    char *SourceDataField;
    char *TargetDataType;
    char *TargetDataField;
};
