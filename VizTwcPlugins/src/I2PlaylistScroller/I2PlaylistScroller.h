// I2PlaylistScroller.h - reconstructed from I2PlaylistScroller.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2PlaylistScroller\I2PlaylistScroller.h (PDB source list).
// Layout of CI2PlaylistScroller = PDB type (decomp_native/I2PlaylistScroller/I2PlaylistScroller.types.h); Viz fills the parameter
// fields in registration order (see Register).
#pragma once

#include <evCommon.h>

class CI2PlaylistScroller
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
    ~CI2PlaylistScroller();
    CI2PlaylistScroller();

    static int Register();

public:
    char *DirectorName;
    float PlayOffset;
    int Type;
    bool Advanced;
    int InitialDelay;
    float DelayOffset;
    int LeadOutDelay;
    float LeadOutDelayOffset;
    int DelayVisibilityFrames;
    int InitialTransitionFrames;
    int FinalTruncatedFrames;
    int RepeatedItemCount;
};
