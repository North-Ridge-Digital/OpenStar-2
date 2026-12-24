// I2ScrollerLinkedObject.h - reconstructed from I2ScrollerLinkedObject.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2ScrollerLinkedObject\I2ScrollerLinkedObject.h (PDB source list).
// Layout of CI2ScrollerLinkedObject = PDB type (decomp_native/I2ScrollerLinkedObject/I2ScrollerLinkedObject.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2ScrollerLinkedObject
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
    ~CI2ScrollerLinkedObject();
    CI2ScrollerLinkedObject();

    static int Register();

public:
    char *DataTableContainer;
};
