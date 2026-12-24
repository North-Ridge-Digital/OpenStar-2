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

#if ! defined( EVPLUGIN_KEYFRAME_HANDLE_H )
#define EVPLUGIN_KEYFRAME_HANDLE_H

#include "evPlugin_KEYFRAME_BASE.h"

enum        {  KEY_LOCK_MODE_LOCKED, KEY_LOCK_MODE_SINGLE, KEY_LOCK_MODE_MIRROR };

enum        {  KEY_HANDLE_MODE_SMOOTH, KEY_HANDLE_MODE_LINEAR, KEY_HANDLE_MODE_JUMP };

// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------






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






#endif // EVPLUGIN_KEYFRAME_HANDLE_H
