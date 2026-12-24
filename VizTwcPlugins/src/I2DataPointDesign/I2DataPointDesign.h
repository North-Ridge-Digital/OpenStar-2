// I2DataPointDesign.h - reconstructed from I2DataPointDesign.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2DataPointDesign\I2DataPointDesign.h.
// Member layout and declaration order: PDB type CI2DataPointDesign (decomp_native/I2DataPointDesign/).
#pragma once

#include <evCommon.h>
#include <evObjects.h>
#include "road.h"
#include "labeldata.h"
#include "util.h"

class CI2DataPointDesign
{
private:
    // One placement candidate offered to the LabelManager (36 bytes).
    struct preset
    {
        float tipX;
        float tipY;
        float labelBBoxLeft;
        float labelBBoxRight;
        float labelBBoxTop;
        float labelBBoxBottom;
        union
        {
            float x;        // Single: container position of this candidate
            int child;      // Multi: index of the child design to show
        };
        float y;
        float z;
    };

    char* DesignTargetContainer;                // +0   (not read by the plugin)
    int DesignType;                             // +4   0 Single, 1 Multi, 2 Fixed
    float m_fLat;                               // +8   from 'LALO'
    float m_fLon;                               // +12
    bool m_Locked;                              // +16  'PASS' > 1: keep the preset chosen before
    preset m_LockedPreset;                      // +20  last preset applied by 'SETP'
    preset* m_Presets;                          // +56
    int m_PresetCount;                          // +60
    evVertex3D m_InitialPos;                    // +64  position from 'LALO'
    CI2DesignAutoLayoutData m_AutoLayoutData;   // +76  from the parent's I2DesignAutoLayout
    CI2MapData m_MapData;                       // +88  from the I2Map above
    float clipBBoxLeft;                         // +104 map frame minus the I2Map clip margins
    float clipBBoxBottom;
    float clipBBoxRight;
    float clipBBoxTop;                          // +116

    void UpdateAutoLayoutData();
    void UpdateMapData();
    bool CalcDimensions(preset* lr, int preset);
    bool CalcSingleDesign(preset* lr, int preset);
    bool CalcMultiDesign(preset* lr, int preset);
    void MoveToPreset(int preset);

public:
    static int Register();
    CI2DataPointDesign();
    ~CI2DataPointDesign();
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
