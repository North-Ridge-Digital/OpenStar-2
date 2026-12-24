// I2DataPoint.h - reconstructed from I2DataPoint.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2DataPoint\I2DataPoint.h (PDB source list).
// Layout of CI2DataPoint = PDB type (decomp_native/I2DataPoint/I2DataPoint.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2DataPoint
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
    ~CI2DataPoint();
    CI2DataPoint();

    static int Register();

public:
    bool useSequence;
    int sequenceGroup;
    int sequenceNum;
};
