// I2Map.cpp - reconstructed from I2Map.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Map\I2Map.cpp (functions in PDB line
// order 58..297). Every function carries its address in the original image; raw output:
// decomp_native/I2Map/. Original compiled without optimization (/Od): each statement result is
// stored to its double/float variable, which this source reproduces statement by statement.
//
// What it does: sits on the map container of an i2 map scene, next to the Vizrt CWMClient
// (Curious World Maps) function. "Get Cmr" turns Lon/Lat/Width (nautical miles) into a CWMClient
// request whose texture size and lat/lon box match the 3DMapSetting window on the Mercator
// projection; the Clip* values are handed to the label designs via the 'OPTS' message.
#include "I2Map.h"
#include <new>
#include <math.h>

// 0x10005020
char const * const CI2Map::PLUGIN_NAME =
    "I2Map";

// 0x10005024
char const * const CI2Map::PLUGIN_FOLDER =
    "I2";

// 0x10005028
char const * const CI2Map::PLUGIN_INFO =
    "                                    I2Map\n"
    "\n"
    "Purpose:\n"
    "\tThe I2Map plugin is used to create a geo-referenced map cut.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2Map plugin needs to be placed beneath a geo-referenced base\n"
    "\tmap.\n"
    "\t\n"
    "\n"
    "Usage:\n"
    "\tOn the I2Map container make sure there is a CWMClient plugin and that.\n"
    "\tthe plugin is set to the the CMR tab.                                 \n"
    "   \n"
    "\n"
    "Parameters:\n"
    "\t\n"
    "Errors:\n"
    "\n"
    "\tCWMClient viewWhat value is not set to 'CMR mode':\n"
    "\t\tThe CWMClient plugin must be on the CMR tab.\n"
    "\t\t\n"
    "\tmissing CWMClient plugins:\n"
    "\t\tThe CWMClient plugins are missing.\n"
    "\t\t\n"
    "\tParent Map Container is not valid:\n"
    "\t\tThe container dragged to the 'Parent Map Container' is not a \n"
    "\t\tvalid I2Map. Fix any errors for the I2Map.\n";

// ------------------------------------------------------------------ plugin entry points
// 0x10002540 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2Map::Register();
}

// 0x10002520 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2Map;
}

// 0x10002500 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2Map*>(pData)->~CI2Map();
}

// 0x100024e0 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2Map*>(pData)->OnExecPerField();
}

// 0x10003230 _PLUGIN_EXEC_ACTION (PDB line 81; placed after OnCommand in the image)
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2Map*>(pData)->OnCommand(nID);
}

// 0x100024c0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2Map*>(pData)->OnChanged(iVarID);
}

// 0x100024a0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2Map*>(pData)->OnUpdateUI();
}

// 0x10002480 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2Map*>(pData)->OnSave();
}

// 0x10002450 _PLUGIN_DISPATCHER_CALLBACK
PLUGINFUNC void PLUGIN_DISPATCHER_CALLBACK(void *pData, unsigned long msg, unsigned long param, unsigned long& ret)
{
    static_cast<CI2Map*>(pData)->OnDispatcher(msg, param, ret);
}

// ------------------------------------------------------------------ CI2Map
// 0x10002280 public: static int __cdecl CI2Map::Register(void)
int CI2Map::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    const char* imagery[4];
    imagery[0] = "Topo";
    imagery[1] = "Satellite";
    imagery[2] = "Enhanced";
    imagery[3] = NULL;
    evRegisterParameterRadio("imageryType", "Imagery Type", 0, imagery);
    evRegisterParameterFloat("clipLeft", "Clip Left", 0.0f, 0.0f, 100.0f);
    evRegisterParameterFloat("clipRight", "Clip Right", 0.0f, 0.0f, 100.0f);
    evRegisterParameterFloat("clipTop", "Clip Top", 0.0f, 0.0f, 100.0f);
    evRegisterParameterFloat("clipBottom", "Clip Bottom", 0.0f, 0.0f, 100.0f);
    evRegisterParameterFloat("CmrLon", "Lon", 0.0f, -180.0f, 180.0f);
    evRegisterParameterFloat("CmrLat", "Lat", 0.0f, -180.0f, 180.0f);
    evRegisterParameterFloat("CmrWidth", "Width (Nautical Miles)", 10.0f, 0.0000099999997f, 10000.0f);
    evRegisterPushButton("getCmr", "Get Cmr", 2);
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(sizeof(CI2Map));    // 36
    return 0;
}

// 0x10002250 public: __thiscall CI2Map::CI2Map(void)
CI2Map::CI2Map()
{
    scene.local();
}

// 0x10002240 public: __thiscall CI2Map::~CI2Map(void)
CI2Map::~CI2Map()
{
}

// 0x10002230 public: void __thiscall CI2Map::OnSave(void)
void CI2Map::OnSave()
{
}

// 0x10002220 public: void __thiscall CI2Map::OnExecPerField(void)
void CI2Map::OnExecPerField()
{
}

// 0x100021e0 private: double __thiscall CI2Map::NauticalMilesToLongDegrees(double, double)
// 60.075 NM per degree of longitude at the equator (not 60), scaled by cos(latitude).
double CI2Map::NauticalMilesToLongDegrees(double lat, double nmiles)
{
    double c = cos(lat * 0.0174533);
    return nmiles / (60.075 * c);
}

// 0x100021a0 private: double __thiscall CI2Map::LongDegreesToNauticalMiles(double, double)
double CI2Map::LongDegreesToNauticalMiles(double lat, double degrees)
{
    double c = cos(lat * 0.0174533);
    return degrees * 60.075 * c;
}

// 0x10002140 private: double __thiscall CI2Map::MapToImage(double, double)
// Mercator: y = ln(tan(lat/2 + 45 deg)) in degrees, times map_scale.
double CI2Map::MapToImage(double lat, double map_scale)
{
    double y = lat * 0.0174533;
    y = log(tan(y / 2.0 + 0.7853981633974483));
    y = y / 0.0174533;
    return y * map_scale;
}

// 0x100020d0 private: double __thiscall CI2Map::ImageToMap(double, double)
// Inverse Mercator: lat = 2*(atan(exp(y)) - 45 deg).
double CI2Map::ImageToMap(double y, double map_scale)
{
    double lat = y / map_scale;
    lat = lat * 0.0174533;
    lat = exp(lat);
    lat = atan(lat);
    lat = (lat - 0.7853981633974483) * 2;
    lat = lat / 0.0174533;
    return lat;
}

// 0x10002090 int __cdecl RoundUpTexture(int)
// Rounds up to a multiple of 4 (C '%' semantics, so negative sizes are not rounded the same way).
int RoundUpTexture(int size)
{
    return (size % 4) ? size + 4 - size % 4 : size;
}

// 0x10002550 public: void __thiscall CI2Map::OnCommand(int)
// "Get Cmr" (2). Every precondition failure returns silently.
//   half width in degrees  deg = NM2Deg(CmrLat, CmrWidth/2); lon range CmrLon -/+ deg
//   window aspect          scaleXYRatio = widthPct*aspect/heightPct; image_aspect = 1/scaleXYRatio
//   Mercator scale         the window's longer side spans the lon range: map_scale (image units per
//                          Mercator degree) and v_offset (half height in Mercator degrees)
//   lat range              ImageToMap(MapToImage(CmrLat) -/+ v_offset)
//   texture                width  = RoundUp4(widthPct * renderer width / 100)
//                          height = RoundUp4(widthPct * renderer width / (dLon/dLat) / 100)
// and writes textureWidth/Height, CmrLon/Lat = box center, CmrSizeUnits = 3, CmrWidth = box width
// in NM at the center latitude to the container's CWMClient, then presses its getCmr.
void CI2Map::OnCommand(int nID)
{
    if (nID == 2)
    {
        PLUGIN_PARAMETER windowWidthPercents("3DMapSetting", "windowWidthPercents");
        PLUGIN_PARAMETER windowHeightPercents("3DMapSetting", "windowHeightPercents");
        FUNCTION fn3DMapSetting;
        PLUGIN_PARAMETER textureWidth("CWMClient", "textureWidth");
        PLUGIN_PARAMETER textureHeight("CWMClient", "textureHeight");
        PLUGIN_PARAMETER cmrLon("CWMClient", "CmrLon");
        PLUGIN_PARAMETER cmrLat("CWMClient", "CmrLat");
        PLUGIN_PARAMETER cmrSizeUnits("CWMClient", "CmrSizeUnits");
        PLUGIN_PARAMETER cmrWidth("CWMClient", "CmrWidth");
        PLUGIN_PARAMETER getCmr("CWMClient", "getCmr");
        FUNCTION fnCWMClient;

        if (!scene.get_function(fn3DMapSetting, "3DMapSetting"))
            return;
        if (!fn3DMapSetting.get(windowWidthPercents))
            return;
        if (!fn3DMapSetting.get(windowHeightPercents))
            return;
        float aspect;
        if (!EVEREST::get_aspect(&aspect))
            return;
        int out_x, out_y;
        if (!EVEREST::get_out_renderer_size(&out_x, &out_y))
            return;
        CONTAINER cont;
        cont.local();
        if (!cont.get_function(fnCWMClient, "CWMClient"))
            return;

        double deg = NauticalMilesToLongDegrees(CmrLat, CmrWidth * 0.5);
        double lowerLeft_Longitude = CmrLon - deg;
        double upperRight_Longitude = CmrLon + deg;
        double scaleXYRatio = windowWidthPercents.get_data_float() * aspect / windowHeightPercents.get_data_float();
        double map_width = upperRight_Longitude - lowerLeft_Longitude;
        double image_aspect = 1 / scaleXYRatio;
        double map_scale;
        double v_offset;
        if (image_aspect < 1)
        {
            map_scale = 360.0 / image_aspect / map_width;
            v_offset = 180.0;
        }
        else
        {
            map_scale = 360.0 / map_width;
            v_offset = 180.0 * image_aspect;
        }
        double center_y = MapToImage(CmrLat, map_scale);
        double lowerLeft_Latitude = ImageToMap(center_y - v_offset, map_scale);
        double upperRight_Latitude = ImageToMap(center_y + v_offset, map_scale);
        double center_Longitude = (upperRight_Longitude - lowerLeft_Longitude) / 2.0 + lowerLeft_Longitude;
        double center_Latitude = (upperRight_Latitude - lowerLeft_Latitude) / 2.0 + lowerLeft_Latitude;
        float horizontalDistance = LongDegreesToNauticalMiles(center_Latitude, upperRight_Longitude - lowerLeft_Longitude);
        scaleXYRatio = (upperRight_Longitude - lowerLeft_Longitude) / (upperRight_Latitude - lowerLeft_Latitude);

        textureWidth = RoundUpTexture((int)(windowWidthPercents.get_data_float() * out_x / 100.0));
        textureHeight = RoundUpTexture((int)(windowWidthPercents.get_data_float() * out_x / scaleXYRatio / 100.0));
        cmrLon = center_Longitude;
        cmrLat = center_Latitude;
        cmrSizeUnits = 3;
        cmrWidth = horizontalDistance;
        getCmr.setNotify();

        if (!fnCWMClient.set(textureWidth))
            return;
        if (!fnCWMClient.set(textureHeight))
            return;
        if (!fnCWMClient.set(cmrLon))
            return;
        if (!fnCWMClient.set(cmrLat))
            return;
        if (!fnCWMClient.set(cmrSizeUnits))
            return;
        if (!fnCWMClient.set(cmrWidth))
            return;
        if (!fnCWMClient.set(getCmr))
            return;
    }
}

// 0x10002080 public: void __thiscall CI2Map::OnChanged(int)
void CI2Map::OnChanged(int iVarID)
{
}

// 0x10002070 public: void __thiscall CI2Map::OnUpdateUI(void)
void CI2Map::OnUpdateUI()
{
}

// 0x10002010 public: void __thiscall CI2Map::OnDispatcher(unsigned long, unsigned long, unsigned long &)
// 'OPTS' (0x4F505453): copy the four clip percentages into the caller's CI2MapData (sent by
// I2DataPointDesign::UpdateMapData).
void CI2Map::OnDispatcher(unsigned long msg, unsigned long param, unsigned long& ret)
{
    switch (msg)
    {
    case 'OPTS':
        {
            CI2MapData* data = (CI2MapData*)param;
            data->clipLeft = clipLeft;
            data->clipRight = clipRight;
            data->clipTop = clipTop;
            data->clipBottom = clipBottom;
        }
        break;
    }
}
