// I2Map.h - reconstructed from I2Map.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Map\I2Map.h.
// Member layout and declaration order: PDB type CI2Map (decomp_native/I2Map/).
#pragma once

#include <evCommon.h>
#include <evObjects.h>
#include "road.h"
#include "labeldata.h"

class CI2Map
{
private:
    int imageryType;    // +0  0 Topo, 1 Satellite, 2 Enhanced (not read by the plugin)
    float clipLeft;     // +4  percent of the map frame hidden on each side
    float clipRight;    // +8
    float clipTop;      // +12
    float clipBottom;   // +16
    float CmrLon;       // +20 requested map center
    float CmrLat;       // +24
    float CmrWidth;     // +28 requested horizontal extent, nautical miles
    SCENE scene;        // +32 the scene the plugin lives in (set by the constructor)

    double NauticalMilesToLongDegrees(double lat, double nmiles);
    double LongDegreesToNauticalMiles(double lat, double degrees);
    double MapToImage(double lat, double map_scale);
    double ImageToMap(double y, double map_scale);

public:
    static int Register();
    CI2Map();
    ~CI2Map();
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
