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

#if ! defined( EV_PLUGIN_VIEWPORT_H )
#define EV_PLUGIN_VIEWPORT_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class VIEWPORT : public BASE
{
public:
    void operator=(int);            

    int set_active( int on );
    int get_active( int* on );

    int set_origin( int x, int y );
    int get_origin( int* x, int* y );

    int set_size( int width, int height );
    int get_size( int* width, int* height );

    int set_camera( int cam );
    int get_camera( int* cam );

    int set_clear_color( float r, float g, float b, float a );
    int get_clear_color( float* r, float* g, float* b, float* a );

    int enable_clear_color( bool enable );
    int enable_clear_depth( bool enable );
    int enable_clear_stencil( bool enable );

    int set_mask(int pos, bool val);
    int reset_mask(bool val);

    int enable_color_mask( bool enable );
    int set_color_mask(bool r, bool g, bool b, bool a);

    int enable_stereo( bool enable );
    int set_stereo_buffer( int buffer );
   
    // For manipulating the camera shown in the viewport
    int set_camera_crop(bool isCrop);
    int get_camera_crop(bool& isCrop);
    int set_camera_crop_offset(float xOffset, float yOffset);
    int get_camera_crop_offset(float& xOffset, float& yOffset);
    int set_camera_crop_size(float xSize, float ySize);
    int get_camera_crop_size(float& xSize, float& ySize);

    int set_camera_use_auto_aspect(bool isAutoAspect);
    int get_camera_use_auto_aspect(bool& isAutoAspect);
    int set_camera_use_pos_offset(bool isPosOffset);
    int get_camera_use_pos_offset(bool& isPosOffset);
    int set_camera_use_dir_offset(bool isDirOffset);
    int get_camera_use_dir_offset(bool& isDirOffset);
    int set_camera_use_center_offset(bool isCenterOffset);
    int get_camera_use_center_offset(bool& isCenterOffset);
    int set_camera_dir_offset(float x, float y, float z);
    int get_camera_dir_offset(float& x, float& y, float& z);
    int set_camera_pos_offset(float x, float y, float z);
    int get_camera_pos_offset(float& x, float& y, float& z);
    int set_camera_center_offset(float xOffset, float yOffset);
    int get_camera_center_offset(float& xOffset, float& yOffset);
};

#endif // EV_PLUGIN_VIEWPORT_H
