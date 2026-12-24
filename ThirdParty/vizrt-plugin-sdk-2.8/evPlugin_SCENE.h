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

#if ! defined( EV_PLUGIN_SCENE_H )
#define EV_PLUGIN_SCENE_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class MATERIAL;
class TEXTURE;
class FUNCTION;
class CONTAINER;
class evVertex3D;
class CAMERA;
class STAGE;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
//=========================================================================
// SCENE OBJECT
//=========================================================================
class SCENE : public BASE
{
public:
    void local();                               // get the local scene which is loaded

    int get_background_color(MATERIAL&);        // get background color
    int set_background_color(MATERIAL&);        // set background color

    int get_background_image(TEXTURE&);     // get background image
    int set_background_image(TEXTURE&);     // set background image

    int get_background_image_active(bool *value);
    int set_background_image_active(bool value);
    
    enum alpha_clear_value { ALPHA_VIRTUAL, ALPHA_FULLSCREEN, ALPHA_OVERLAY };
    int get_alpha_clear_value(int* value);      // get alpha clear value -> enum alpha_clear_value
    int set_alpha_clear_value(int value);       // set alpha clear value with alpha_clear_value enum

    int set_background_alpha(float fVal );      // set the alpha  value 0 - 100
    enum video_format { FORMAT_RGB=0x1907, FORMAT_RGBA=0x1908 };
    int get_video_format(int video, int* value);    // get video format -> enum video format
    int set_video_format(int video, int value);     // set video format with video_format enum

    enum video_download { DOWNLOAD_PROGRESSIVE, DOWNLOAD_INTERLACED };
    int get_video_download(int video, int *value);  // get video format download method -> enum video download
    int set_video_download(int video, int value);   // set video format download method with video_download enum
    
    int get_current_camera(int* value);             // get the current camera of this scene
    int set_current_camera(int value);              // set the current camera 

    int get_function(FUNCTION& value, char* function_name); // get scene plugin with function plugin name
    int create_function(char *function_name);       // creates a new scene plugin
    int delete_function(char *function_name);       // deletes a scene plugin

    // activate/deactivate the auto key feature
    int get_auto_key_active(bool *value);
    int set_auto_key_active(bool value);
    
    // set/get the position which is used to calculate the auto key
    int get_auto_key_position(float* x, float* y, float* z);
    int set_auto_key_position(float x, float y, float z);
    
//    int set_function(char *function_path);
    
    static int redraw();                            // redraw the scene

    // handle the root container of the scene
    int has_root();
    int create_root();
    int get_root(CONTAINER &container);
    int get_container(const char *name, CONTAINER &container);

    
    int get_name( const char** name );
	int getSavedName(const char** value);

    // s2v stuff
    int get_s2v_index(int *index);
    int set_s2v_index(int index);
    
    int get_s2v_name(int index, char **name);
    int set_s2v_name(int index, const char* name);
    
    int get_s2v_pos(int index, evVertex3D *position);
    int set_s2v_pos(int index, const evVertex3D& position);
    
    int get_s2v_rot(int index, float *angle);
    int set_s2v_rot(int index, const float angle);

    int get_s2v_center(int index, evVertex3D& position);
    int set_s2v_center(int index, const evVertex3D& position);    

    int set_culling(bool value);
    int get_culling(bool *value);

    enum transp_sort_mode
    {
        SORT_TRANSP_OFF = 0,
        SORT_TRANSP_ON = 1,
        SORT_TRANSP_WITH_ORDER = 2
    };
    enum opaque_sort_mode
    {
        SORT_OPAQUE_OFF = 0,
        SORT_OPAQUE_BY_Z = 2,
        SORT_OPAQUE_BY_GSTATE = 3,
        SORT_OPAQUE_BY_GSTATE_AND_Z = 4
    };

    enum sort_priority
    {
        SORT_PRI_ENTEXTURE,
        SORT_PRI_TEXTURE,
        SORT_PRI_ENLIGHTING,
        SORT_PRI_BACKFACE,
        SORT_PRI_TWOSIDED_LIGHTING,

        SORT_PRI_END,
        SORT_NUM_PRI
    };


    int set_zsort(int transp_mode, int opaque_mode);
    int get_zsort(int *transp_mode, int *opaque_mode);
    int set_zsort_order_tolerance(float ftolerance);
    int get_zsort_order_tolerance(float *ftolerance);
    int set_sort_priority_list(int *plist);
    int get_sort_priority_list(int *plist);

    int set_depth_buffer_state(bool value);
    int get_depth_buffer_state(bool *value);

    int set_use_relevant_area(bool value);
    int get_use_relevant_area(bool *value);
    int set_relevant_area(float x0, float y0, float x1, float y1);
    int get_relevant_area(float *x0, float *y0, float *x1, float *y1);
    int get_camera(CAMERA& camera, int witch);
    int get_stage(STAGE &stage);
    int set_edited_container(CONTAINER container );
    int clear_edited_container( );
    int get_edited_container(CONTAINER &container );

    int set_camera_near(float Val );
    int set_camera_far(float Val );
    int get_camera_near(float *Val );
    int get_camera_far(float *Val );
    int snap();
    int recall();
    int set_changed();
    
};


#endif // EV_PLUGIN_SCENE_H
