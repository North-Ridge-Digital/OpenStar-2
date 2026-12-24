// Random3DObject.h - reconstructed from Random3DObject.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\Random3DObject\Random3DObject.h (PDB source list).
// Layout of CRandom3DObject = PDB type (decomp_native/Random3DObject/Random3DObject.types.h):
// three string parameters filled by Viz in registration order, then two SDK objects
// (total size 20 = evRegisterTotalSize in Register).
#pragma once

#include <evCommon.h>
#include <evObjects.h>

class CRandom3DObject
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
    ~CRandom3DObject();
    CRandom3DObject();

    static int Register();

public:
    char *InputField;       // +0  "InputField"     data field name, forwarded to DataParameter
    char *InputString;      // +4  "InputString"    written by DataParameter; hidden in the GUI
    char *InputDirectory;   // +8  "InputDirectory"
    CONTAINER local;        // +12 the plugin's own container
    FUNCTION dataParameter; // +16 the DataParameter function plugin on that container
};
