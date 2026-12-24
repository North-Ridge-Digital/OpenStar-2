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

#if ! defined( EVPLUGIN_KEYFRAME_EVENT_H )
#define EVPLUGIN_KEYFRAME_EVENT_H

#include "evPlugin_KEYFRAME_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------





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



#endif // EVPLUGIN_KEYFRAME_EVENT_H
