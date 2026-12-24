// I2Scroller.h - reconstructed from I2Scroller.evp (TWC i2 7.0.0, VC9, no version resource) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Scroller\I2Scroller.h (PDB source list).
// Member layout and declaration order: PDB type CI2Scroller (decomp_native/I2Scroller/). Viz fills
// the parameter fields (first nine members) in registration order.
#pragma once

#include <evCommon.h>
#include <evObjects.h>
#include "road.h"
#include "labeldata.h"
#include "util.h"

class CI2Scroller
{
private:
    char* ScrollElementDesignContainer;     // +0  container parameter "#<id>"
    char* LinkedObjectContainer;            // +4
    int Mode;                               // +8  0 Repeat, 1 Play Once
    char* HideOnEndContainer;               // +12
    bool VariableSpeed;                     // +16
    float MinSpeed;                         // +20
    float MaxSpeed;                         // +24
    int ScrollTime;                         // +28 frames
    char* TextToSpeechObjectContainer;      // +32
    bool readyToReInit;                     // +36 set by button 1 (OnElementSourceChanged)
    bool readyToFire;                       // +37 set by button 2 in Repeat mode once armed
    int scrolled;                           // +40 OnScrollEvent count in Play Once mode

public:
    static int Register();
    CI2Scroller();
    ~CI2Scroller();
    void OnExecPerField();
    void OnSave();
    void OnCommand(int nID);
    void OnChanged(int iVarID);
    void OnUpdateUI();
    void OnDispatcher(unsigned long msg, unsigned long param, unsigned long& ret);

private:
    static char const * const PLUGIN_NAME;
    static char const * const PLUGIN_FOLDER;
    static char const * const PLUGIN_INFO;
};
