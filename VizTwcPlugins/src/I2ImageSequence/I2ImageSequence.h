// I2ImageSequence.h - reconstructed from I2ImageSequence.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2ImageSequence\I2ImageSequence.h (PDB source list).
// Layout of CI2ImageSequence = PDB type (decomp_native/I2ImageSequence/I2ImageSequence.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2ImageSequence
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
    ~CI2ImageSequence();
    CI2ImageSequence();

    static int Register();

public:
    char *SequenceType;
};
