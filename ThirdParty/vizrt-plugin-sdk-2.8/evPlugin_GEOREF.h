/*! @file
    @brief this file is part of the viz pluginlib.
 */

/* ============================================================================= *
 *                                                                               *
 *  Copyright 2006 PEAK software technologies GmbH                               *
 *  All Rights Reserved.                                                         *
 *                                                                               *
 *  This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;          *
 *  the contents of this file may not be disclosed to third parties, copied or   *
 *  duplicated in any form, in whole or in part, without the prior written       *
 *  permission of PEAK software technologies GmbH                                *
 *                                                                               *
 * ============================================================================= */

/*  CAUTION: 
 *  --------
 *  This file contains no user-modifiable data
 *  Under no circumstances change anything in this file without an
 *  explicit order from an employee of PEAK software technologies GmbH
 *
 */

#if ! defined( EVPLUGIN_GEOREF_H )
#define EVPLUGIN_GEOREF_H


#include "evPlugin_BASE.h"




enum EvGeoRefType
{
    EV_GEOREF_TYPE_NONE,
    EV_GEOREF_TYPE_SATELLITE,
    EV_GEOREF_TYPE_POLAR_STEREOGRAPHIC,
    EV_GEOREF_TYPE_STORM_MM5 = EV_GEOREF_TYPE_POLAR_STEREOGRAPHIC,
    EV_GEOREF_TYPE_GEOTIFF,
    EV_GEOREF_TYPE_VIZMAPS,
    EV_GEOREF_TYPE_SPLINE_2D,
    EV_GEOREF_TYPE_RADAR,
    EV_GEOREF_TYPE_UNPROJECTED,
    EV_GEOREF_TYPE_PLUGIN
};

enum EvGeoRefTypeMM5
{
    EV_GEOREF_MM5_UK,
    EV_GEOREF_MM5_SWEDEN,
    EV_GEOREF_MM5_USA,
    EV_GEOREF_MM5_CUSTOM,
    EV_GEOREF_MM5_EPSON,
};

enum EvGeoRefTypeSat
{
    EV_GEOREF_SAT_D1, 
    EV_GEOREF_SAT_D2, 
    EV_GEOREF_SAT_D3,
    EV_GEOREF_SAT_D4, 
    EV_GEOREF_SAT_D5, 
    EV_GEOREF_SAT_D6, 
    EV_GEOREF_SAT_D7, 
    EV_GEOREF_SAT_D8,
    EV_GEOREF_SAT_D9, 
    EV_GEOREF_SAT_GOES_WEST, 
    EV_GEOREF_SAT_GOES_EAST,
    EV_GEOREF_SAT_GMS,
    EV_GEOREF_SAT_IODC,
    EV_GEOREF_SAT_GOES9,
    EV_GEOREF_SAT_AUS,
    EV_GEOREF_SAT_EUMETSAT,
    EV_SAT_STORM,  // PROJECTION for GUI
    EV_SAT_GEOREF, // PROJECTION for GUI
    EV_GEOREF_SAT_SAT_D2D3,
};


class GEOREF : public BASE
{
public:
    int get_id();

    // Geographical (longitude, latitude,z) to position (x,y) conversion
    bool lonLat2xy(double longitude, double latitude, double height ,float& x, float& y, float& z);
    bool xy2LonLat(float x, float y, float z, double& longitude, double& latitude, double& height);

    // Normalized means that x,y are between [0,1] (i.e. for texture coordinates where image size is not important)
    // tx, ty, tz should be between [0,1]
    bool lonLat2xyNormalized(double longitude, double latitude, double height ,float& tx, float& ty, float& tz);
    bool xy2LonLatNormalized(float tx, float ty, float tz, double& longitude, double& latitude, double& height);

    // Model means "natural" values of the projection (i.e. without translating to raster=image space.. we might have no image at all)
    bool lonLat2xyModel(double longitude, double latitude, double height ,float& x, float& y, float& z);
    bool xy2LonLatModel(float x, float y, float z, double& longitude, double& latitude, double& height);

    // See EvGeoRefType above
    void get_type(int* georefType);
    void set_type(int georefType);

    // See above EvGeoRefTypeSat for Sat and EvGeoRefTypeMM5 for MM5
    void get_subtype(int* georefSubType);
    void set_subtype(int georefSubType);

    bool getLonLatBBox(double& minLon, double& maxLon, double& minLat, double& maxLat);

    // Get parameters of various geoRefences
    void setParameterLong(const char* paramName, long val);
    void getParameterLong(const char* paramName, long& val);
    void setParameterFloat(const char* paramName, float val);
    void getParameterFloat(const char* paramName, float& val);
    void setParameterDouble(const char* paramName, double val);
    void getParameterDouble(const char* paramName, double& val);
    void setParameterString(const char* paramName, const char* str, int maxSize);
    void getParameterString(const char* paramName, const char* str, int maxSize);

    long getChangeID(void);

    int copy_properties(GEOREF&);   // copy all properties from another georef
};

#endif // EVPLUGIN_GEOREF_H
