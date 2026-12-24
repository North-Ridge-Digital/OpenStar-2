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

#if ! defined( EVPLUGIN_KEYFRAME_COLOR_H )
#define EVPLUGIN_KEYFRAME_COLOR_H

#include "evPlugin_KEYFRAME_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------





class KEYFRAME_COLOR : public KEYFRAME_BASE
{
public:
    // Values are between [0-1]
    int get(float* r, float* g, float* b, float* a);
    int set(float r, float g, float b, float a);
};

#endif // EVPLUGIN_KEYFRAME_COLOR_H
