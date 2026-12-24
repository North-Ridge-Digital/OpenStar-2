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

#if ! defined( EVPLUGIN_CHANNEL_H)
#define EVPLUGIN_CHANNEL_H

#include "evPlugin_BASE.h"



// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class KEYFRAME_BASE;



// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------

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
    int set_dummy_animation(bool bDummyAnimation);
    int get_build_count(int* build_count);

};
class CHANNEL_POS : public CHANNEL
{
public:
    //Set/Get Closed Path
    int get_closed(int* closed);
    int set_closed(int closed);

    //Path Length
    int get_total_path_length(double* totalLength);

    //
    int set_calculate_direction(bool value);
    int get_calculate_direction(bool* value);
    int get_last_direction(float* x, float* y, float* z);
    int get_direction_by_time(double time, float* x, float* y, float* z);
    int get_frame_by_time(double time, float* x, float* y, float* z);

};

class CHANNEL_FLOAT : public CHANNEL
{
public:
    int get_frame_by_time(double time, float* val);
};


#endif // EVPLUGIN_CHANNEL_H
