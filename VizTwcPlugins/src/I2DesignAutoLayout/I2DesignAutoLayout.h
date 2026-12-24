// I2DesignAutoLayout.h - reconstructed from I2DesignAutoLayout.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2DesignAutoLayout\I2DesignAutoLayout.h.
// Member layout and declaration order: PDB type CI2DesignAutoLayout (decomp_native/I2DesignAutoLayout/).
#pragma once

#include <evCommon.h>
#include <evObjects.h>
#include "road.h"
#include "labeldata.h"

class CI2DesignAutoLayout
{
private:
    float moveAmount;           // +0  "MoveAmount"  (percent)
    int moveSteps;              // +4  "MoveStep"
    int layoutFrame;            // +8  "LayoutFrame" (read by the i2 controller, not by the plugin)
    int maxLabels;              // +12 "MaxLabels"
    bool advanced;              // +16 "Advanced"
    int waitFrames;             // +20 "WaitFrames" (not read by the plugin)
    FUNCTION fnLabelManager;    // +24 the scene's LabelManager function, found by DoLayout

    void DoLayout();
    void DoPass(unsigned long pass);
    bool DeleteInactive(const char* plugin);
    void HideInactiveRoadLables();

public:
    static int Register();
    CI2DesignAutoLayout();
    ~CI2DesignAutoLayout();
    void OnExecPerField();
    void OnSave();
    void OnCommand(int nID);
    void OnChanged(int iVarID);
    void OnUpdateUI();
    // Declared in the PDB type, never defined (no code, no call).
    void OnExitRenderer();
    void OnEnterRenderer();
    void OnDispatcher(unsigned long msg, unsigned long param, unsigned long& ret);

private:
    static char const * const PLUGIN_NAME;
    static char const * const PLUGIN_FOLDER;
    static char const * const PLUGIN_INFO;
};
