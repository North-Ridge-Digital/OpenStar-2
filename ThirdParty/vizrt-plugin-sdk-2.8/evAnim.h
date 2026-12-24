/*! @file
    @brief this file is part of the viz pluginlib.
 */


/**=============================================================================**
 **                                                                             **
 ** Copyright 1999, PEAK software technologies GmbH                             **
 ** All Rights Reserved.                                                        **
 **                                                                             **
 ** This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;         **
 ** the contents of this file may not be disclosed to third parties, copied or  **
 ** duplicated in any form, in whole or in part, without the prior written      **
 ** permission of PEAK software technologies GmbH                               **
 **                                                                             **
 **=============================================================================**/

/*  CAUTION: 
 *  --------
 *  This file contains no user-modifiable data
 *  Under no circumstances change anything in this file without an
 *  explicit order from an employee of PEAK software technologies GmbH
 *
 */   

#ifndef __EV_ANIM_H__
#define __EV_ANIM_H__

#include "evObjects.h"

enum        {  KEYFRAME_TYPE_NONE, KEYFRAME_TYPE_BOOL, KEYFRAME_TYPE_INT, KEYFRAME_TYPE_FLOAT, 
                KEYFRAME_TYPE_EVENT, KEYFRAME_TYPE_ACTION, KEYFRAME_TYPE_XYZ, KEYFRAME_TYPE_COLOR,
                KEYFRAME_TYPE_DEVICE, KEYFRAME_TYPE_TARGA3200, KEYFRAME_TYPE_SOUND, KEYFRAME_TYPE_CGP_CLIP   };


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CHANNEL;
class KEYFRAME_BASE;



// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------
class ANIMATION : public BASE
{
public:
    // When does the animation of this container start
    int get_start(double* time);    // When does the animation of this container start

    // When does the animation end (time of the last keyframe) but also takes swing and 
    //  loop settings of the channel into account
    int get_end(double* time);      

    // Does the object have keyframes with changing values?
    int has_animation(int* isAnimation);

    // The offset values of the animation of a container
    int get_offset(double* time);
    int set_offset(double time);

    // Calculates the animation for a certain time
    int set_timeline(double time);

    // Get the current time in animation
    int get_timeline(double* time);

    int move_keyframe(double startInSeconds, double endInSeconds, double offsetInSeconds);
    int scale_keyFrame(double startInSeconds, double endInSeconds, double originInSeconds, double factor);

    /*
        possible values for location:

        CONTAINER: 
            "ACTIVE" - Is the container visible or not. Key type is KEYFRAME_BOOL
            "VIZ_POSITION" - Position of the container. Key type is KEYFRAME_XYZ
            "ROTATION" - Rotation of the container. Key type is KEYFRAME_XYZ
            "SCALING" - Scaling of the container. Key type is KEYFRAME_XYZ

        CAMERA: 
            "VIZ_POSITION" - Position of the camera. Key type is KEYFRAME_XYZ
            "PAN" - Rotation of camera on Y axis (like azimuth). Key type is KEYFRAME_FLOAT
            "TILT" - Rotation of camera on X axis (like pitch). Key type is KEYFRAME_FLOAT
            "TWIST" - Rotation of camera on Z axis (like roll). Key type is KEYFRAME_FLOAT
            "ZOOM" - Field of view of the camera in Y. Key type is KEYFRAME_FLOAT

            out of focus on Panasonic only: The channels below define the slope for the out of focus: 
            "FOCAL_PLANE_NEAR" - How near is the focal plane away from the camera. Key type is KEYFRAME_FLOAT
            "FOCAL_RANGE_NEAR" - How near (from the plane) is the defocus interpolated. Key type is KEYFRAME_FLOAT 
            "FOCAL_VALUE_NEAR" - What is the min value of the defocus. Key type is KEYFRAME_FLOAT
            "FOCAL_PLANE_FAR" - How far is the focal plane away from the camera. Key type is KEYFRAME_FLOAT
            "FOCAL_RANGE_FAR" - How far (from the plane) is the defocus interpolated. Key type is KEYFRAME_FLOAT
            "FOCAL_VALUE_FAR" - What is the max value of the defocus. Key type is KEYFRAME_FLOAT

        LIGHT:
            "VIZ_POSITION" - Position of the light source. Key type is KEYFRAME_XYZ, 
            "ROTATION" - Rotation of the light source. Key type is KEYFRAME_XYZ
            "COLOR" - Color of the light source. Key type is KEYFRAME_COLOR
            "ACTIVE" - Is the light source visible and active. Key type is KEYFRAME_BOOL
            "EXPONENT" - For spot lights - the drop of light in the cone. Key type is KEYFRAME_FLOAT

            The values of attenuation set of three control parameters that
             indicate how the light source's brightness varies from the center
             if the sphere of illumination outward to the sphere's radius.
            "CONST_ATTENUATION" - For infinite light, Does the light have constant attenuation? Key type is KEYFRAME_FLOAT
            "LINEAR_ATTENUATION" - For infinite light,How the light brightness drops off with the distance from the light. Key type is KEYFRAME_FLOAT
            "QUAD_ATTENUATION" - For infinite light, How the light brightness drops off with the square of distance. Key type is KEYFRAME_FLOAT

        MATERIAL:
            "AMBIENT" - Ambient Color of the material. Key type is KEYFRAME_COLOR
            "DIFFUSE" - Diffuse Color of the material. Key type is KEYFRAME_COLOR
            "SPECULAR" - Specular Color of the material. Key type is KEYFRAME_COLOR
            "EMISSION" - Emission Color of the material. Key type is KEYFRAME_COLOR
            "ALPHA" - Alpha of the material. Key type is KEYFRAME_FLOAT
            "SHININESS" - Shininess of the material. Key type is KEYFRAME_FLOAT

        TEXTURE:
            "MAP_POS_X" - Texture X offset. Key type is KEYFRAME_FLOAT
            "MAP_POS_Y" - Texture Y offset. Key type is KEYFRAME_FLOAT
            "MAP_ROT_X" - Texture X rotation. Key type is KEYFRAME_FLOAT
            "MAP_ROT_Y" - Texture Y rotation. Key type is KEYFRAME_FLOAT
            "MAP_ROT_Z" - Texture Z rotation. Key type is KEYFRAME_FLOAT
            "MAP_SCALE_X" - Texture X scaling. Key type is KEYFRAME_FLOAT
            "MAP_SCALE_Y" - Texture Y scaling.Key type is KEYFRAME_FLOAT
            "BLEND_FACTOR" - Blend between two textures. Key type is KEYFRAME_FLOAT
            "RESOLUTION_TYPE" - Blur or pixel the mipmap texture. Key type is KEYFRAME_BOOL
            "RESOLUTION_VALUE" - Use which mipmap resolution. Key type is KEYFRAME_FLOAT

        EXPERT:
            "WIREFRAME" - Whether to draw geometry as wireframe. Key type is KEYFRAME_BOOL
            "WIREFRAME_WIDTH" - Wireframe lineWidth. Key type is KEYFRAME_FLOAT
            "BACK_SIDE" - Whether to draw both sides. Key type is KEYFRAME_BOOL
            "TWOSIDED_LIGHTING" - Two sided lightning on/off. Key type is KEYFRAME_BOOL
            "ZBUFFER_DRAW" - ZBuffer draw on/off. Key type is KEYFRAME_BOOL

        GEOMETRY - Each geometry has different channels. See example below for "height" channel
            GEOMETRY geom;
            geom.local();
            ANIMATION geomAnim;
            geom.get_animation(geomAnim);
            if ( geomAnim.valid() )
            {
                CHANNEL heightChannel;
                geomAnim.get_channel("height", heightChannel);
            }

        FUNCTION - Each plugin has different channels. See example below for "qq" channel from plugin "myPlugin"
            CONTAINER cont;
            FUNCTION func;
            cont.local();
            cont.get_function(func, "myPlugin");
            if ( func.valid() )
            {
                ANIMATION funcAnim;
                func.get_animation(funcAnim);

                if ( funcAnim.valid() )
                {
                    CHANNEL qqChannel;
                    funcAnim.get_channel("qq", qqChannel);
                }
            }


    */
    int get_channel(const char* chan_location, CHANNEL& channel);

    // If you want to get all channels of a container, you would call this in 
    //  a while loop and exit the loop when get_channel() fails.
    int get_channel(int chanIndex, CHANNEL& channel);

    // Find a keyframe in this animation (name is either $name or #index)
    int search_keyframe(const char* keyName, KEYFRAME_BASE& keyFrame);

    // Delete all the keyframes of this container
    int clear();
};

class CHANNEL : public BASE
{
public:
    int get_swing(int* swing);
    int set_swing(int swing);
    int get_loop(int* loop);
    int set_loop(int loop);
    int get_loop_counter(int* loopCounter);
    int set_loop_counter(int loopCounter);

    // When does the animation of this container start
    int get_start(double* time);

    // When does the animation end (time of the last keyframe) but also takes swing and 
    //  loop settings of the channel into account
    int get_end(double* time);

    int move_keyframe(double startInSeconds, double endInSeconds, double offsetInSeconds);
    int scale_keyframe(double startInSeconds, double endInSeconds, double originInSeconds, double factor);

    // Find a keyframe in this channel by name (name is either $name or #index)
    int search_keyframe(const char* keyFrameName, KEYFRAME_BASE& keyframe);

    // get a keyframe by index. You can loop over all the keyframes until it returns
    // false or the keyframe is NULL
    int get_keyframe(int keyIndex, KEYFRAME_BASE& keyframe);

    int get_keyframes_num(int* numKeyframes);

    // Get the name of the channel
    int get_name(char** channelName);

    // These values are the valid min and max values for the channel. e.g alpha
    //  goes from 0.0 to 100.0. This is mainly used for plugin parameters
    int get_min(double *minValue);
    int get_max(double* maxValue);

    // Delete all the keyframes of this channel
    int clear();

    // Create a keyframe at a certain time
    int create_keyframe(double timeInSeconds, KEYFRAME_BASE& keyframe);

    int delete_keyframe(KEYFRAME_BASE& keyframe);
};

class KEYFRAME_BASE : public BASE
{
public:
    int get_name(char** keyframeName);
    int set_name(const char* keyframeName);

    int get_time(double* timeInSeconds);
    int set_time(double timeInSeconds);

    // The type of the keyframe (KEYFRAME_TYPE_NONE, KEYFRAME_TYPE_BOOL etc. see above)
    int get_type(int* keyType);

    int get_channel(CHANNEL& channel);

    // This will delete the keyframe.
    int clear();
};

class KEYFRAME_HANDLE 
{
public:
    KEYFRAME_HANDLE();
    int object_id;
    int handle_id;

    int get_left_angle(float* leftAngleInDeg);
    int set_left_angle(float leftAngleInDeg);
    int get_right_angle(float* rightAngleInDeg);
    int set_right_angle(float rightAngleInDeg);
    int get_left_weight(float* leftWeightInDeg);
    int set_left_weight(float leftWeightInDeg);
    int get_right_weight(float* rightWeightInDeg);
    int set_right_weight(float rightWeightInDeg);

    // see enum KEY_HANDLE_MODE_SMOOTH, KEY_HANDLE_MODE_LINEAR, KEY_HANDLE_MODE_JUMP
    int get_left_mode(int* leftMode);
    int set_left_mode(int leftMode);
    int get_right_mode(int* rightMode);
    int set_right_mode(int rightMode);

    // see enum KEY_LOCK_MODE_LOCKED, KEY_LOCK_MODE_SINGLE, KEY_LOCK_MODE_MIRROR
    int get_lock_mode(int* lockMode);
    int set_lock_mode(int lockMode);
};

class KEYFRAME_FLOAT : public KEYFRAME_BASE
{
public:
    int get(float* value);
    int set(float value);

    int get_handle(KEYFRAME_HANDLE& handle);
};

class KEYFRAME_BOOL : public KEYFRAME_BASE
{
public:
    int get(int* value);
    int set(int value);
};

class KEYFRAME_INT : public KEYFRAME_BASE
{
public:
    int get(int* value);
    int set(int value);
};

class KEYFRAME_EVENT : public KEYFRAME_BASE
{
public:
    int get_value(int* value);
    int set_value(int value);
    int get_direction(int* direction);
    int set_direction(int direction);
    int get_duration(int* duration);
    int set_duration(int duration);
};

class KEYFRAME_COLOR : public KEYFRAME_BASE
{
public:
    // Values are between [0-1]
    int get(float* r, float* g, float* b, float* a);
    int set(float r, float g, float b, float a);
};

class KEYFRAME_XYZ : public KEYFRAME_BASE
{
public:
    int get(float* x, float* y, float* z);
    int set(float x, float y, float z);

    // handle_id: 0 = regular handle, 1 = speed_handle
    int get_handle(KEYFRAME_HANDLE& handle, int handle_id);
};

#endif // __EV_ANIM_H__
