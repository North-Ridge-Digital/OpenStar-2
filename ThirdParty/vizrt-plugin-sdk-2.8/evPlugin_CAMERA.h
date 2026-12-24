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

#if ! defined( EV_PLUGIN_CAMERA_H )
#define EV_PLUGIN_CAMERA_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class VIZ_POSITION;
class CONTAINER;
class evMatrix;
class ANIMATION;


// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------
//=========================================================================
// CAMERA OBJECT
//=========================================================================
class CAMERA : public BASE
{
public:
    void local();                               // not in use yet!! for camera plugins
    void operator=(int);                        // get camera with number
    void operator=(CAMERA&);                    // copy camera from another camera

    int copy_properties(CAMERA&);               // copy all properties from another camera

    int get_edited(bool *value);

    enum { PERSPECTIVE=0, ORTHOGONAL=2 };
    int get_view(int *value);                   // get view of camera -> enum
    int set_view(int value);                    // set view of camera with enum

    int get_position(VIZ_POSITION&);                // get the position of the camera
    int get_position_ext(VIZ_POSITION&);            // get the position of the external camera
    int set_position(VIZ_POSITION&);                // set position

    int get_direction(VIZ_POSITION&);               // get the direction of the camera
    int set_direction(VIZ_POSITION&);               // set the direction of the camera

    int get_pan(float *value);                  // get pan
    int get_pan_ext(float *value);              // get pan of external camera
    int set_pan(float value);                   // set pan

    int get_tilt(float *value);                 // get tilt
    int get_tilt_ext(float *value);             // get tilt of external camera
    int set_tilt(float value);                  // set tilt

    int get_twist(float *value);                // get twist
    int get_twist_ext(float *value);            // get twist of external camera
    int set_twist(float value);                 // set twist 

    // -- field of view in X direction
    //    (NOTE: ignored and invalid if camera is not in external mode)
    int get_fovx(float *value);                 // get field of view in x
    int get_fovx_ext(float *value);             // get field of view of external camera in x
    int set_fovx(float value);                  // set field of view in x

    // -- field of view in Y direction (NOTE: equal to zoom value in GUI)
    int get_fovy(float *value);                 // get field of view in y
    int get_fovy_ext(float *value);             // get field of view of external camera in y
    int set_fovy(float value);                  // set field of view in y

    // -- center shift in X direction (in pixels)
    int get_cx(float *value);                   // get center shift in x
    int get_cx_ext(float *value);               // get center shift of external camera in x
    int set_cx(float value);                    // set center shift in x

    // -- center shift in Y direction (in pixels)
    int get_cy(float *value);                   // get center shift in y
    int get_cy_ext(float *value);               // get center shift of external camera in y
    int set_cy(float value);                    // set center shift in y

    // -- if value set to true, viz is receiving external camera data
    //    without copying them to its internal camera structures for rendering.
    //    These data can be fetched with the '_ext' functions.
    int get_decouple_external(bool *value);
    int set_decouple_external(bool value);

    // -- is this camera getting its data from an external camera ?
    //    (corresponds to the 'EDITOR/REMOTE' button in the viz camera GUI)
    int get_external_active(bool *value);
    int set_external_active(bool value);
        
    int set_pos_tracking(CONTAINER&);           // set position of container, which is the tracking object
    int get_pos_tracking(CONTAINER&);           // get position of container, which is the tracking object

    int set_rot_tracking(CONTAINER&);           // set rotation of container, which is the tracking object
    int get_rot_tracking(CONTAINER&);           // get rotation of container, which is the tracking object


    int get_pos_tracking_active(int *value);    // is the position tracking active
    int set_pos_tracking_active(int value);     // set the position tracking active or inactive

    int set_pos_tracking_reset();               // reset the position tracking

    int get_rot_tracking_active(int *value);    // is the rotation tracking active
    int set_rot_tracking_active(int value);     // set the rotation tracking active or inactive

    int get_focal_plane(float *value);          // how far is the focal plane away from camera
    int set_focal_plane(float value);           // set the focal plane
    
    
    int set_rot_tracking_reset();               // reset the rotation tracking
    
    int get_matrix(evMatrix&);                  // the result of view and projection
    int get_view_matrix(evMatrix&);             // get the viewing transformation of the camera
    int set_view_matrix(evMatrix&);             // set the viewing transformation of the camera
    int get_projection_matrix(evMatrix&);       // the projection transformation of the camera
    int enable_recompute_matrices(bool);        // enable/disable recompute matrices
    int recompute_matrices();                   //  recompute camera matrices now


    int set_frustum( float left, float right, float bottom, float top );
                                                // sets the frustum in the case of orthographic camera.
    int get_frustum( float* left, float* right, float* bottom, float* top );

// out of focus functions
// these functions only work on the Panasonic hardware


// are we using the remote camera to control the out of focus
    int get_tracking_remote_focus_active(bool *val) ;
    int set_tracking_remote_focus_active(bool val) ;

// is the out of focus linked to the Fov
    int get_link_fov_to_focus_blur(bool *val) ;
    int set_link_fov_to_focus_blur(bool val) ;

//  the next 4 are only relevant when focus is NOT linked to FOV
    int get_focal_plane_near(float *val) ;
    int set_focal_plane_near(float value) ;

    int get_focal_plane_far(float *val) ;
    int set_focal_plane_far(float value) ;

//  the next 4 define the slope for the out of focus  
//  min value 0 max value 100
    int get_focal_range_near(float *val) ;
    int set_focal_range_near(float value) ;

    int get_focal_range_far(float *val) ;
    int set_focal_range_far(float value) ;

//  the next 2 are for how much out of foucs we want as maximum
//  min value 0 max value 100
    int get_focal_value(float *val) ;
    int set_focal_value(float val) ;

// the next 2 are only relevant when focus is linked to FOV
    int get_camera_F_stop(float *val);
    int set_camera_F_Stop(float val );

//  get the external  focus pane 

    int get_focal_plane_external(float *val );

    int get_animation(ANIMATION& animation);
    int create_animation();
    int delete_animation();
};


#endif // EV_PLUGIN_CAMERA_H
