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

#if ! defined( EVPLUGIN_KEYFRAME_BASE_H)
#define EVPLUGIN_KEYFRAME_BASE_H

#include "evPlugin_BASE.h"

enum        {  KEYFRAME_TYPE_NONE, KEYFRAME_TYPE_BOOL, KEYFRAME_TYPE_INT, KEYFRAME_TYPE_FLOAT, 
                KEYFRAME_TYPE_EVENT, KEYFRAME_TYPE_ACTION, KEYFRAME_TYPE_XYZ, KEYFRAME_TYPE_COLOR,
                KEYFRAME_TYPE_DEVICE, KEYFRAME_TYPE_TARGA3200, KEYFRAME_TYPE_SOUND, KEYFRAME_TYPE_CGP_CLIP   };


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CHANNEL;



// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------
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



#endif // EVPLUGIN_KEYFRAME_BASE_H
