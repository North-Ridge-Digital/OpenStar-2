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

#if ! defined( EV_PLUGIN_POSITION_H )
#define EV_PLUGIN_POSITION_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;
class ANIMATION;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
//=========================================================================
// VIZ_POSITION OBJECT
//=========================================================================
class VIZ_POSITION : public BASE
{
public:

    void local();                               // get position of container, on which plugin is dragged on
    void operator=(char*);                      // position of container with containername
    void operator=(CONTAINER&);                 // position of CONTAINER
    void operator=(VIZ_POSITION&);              // copy position from another position
            
    int set(float x, float y, float z);         // set position values
    int get(float *x, float *y, float *z);      // get position values

    int get_animation(ANIMATION& animation);
    int create_animation();
    int delete_animation();
};

#ifndef DONT_DECLARE_POSITION_TYPEDEF
typedef VIZ_POSITION POSITION;
#endif


#endif // EV_PLUGIN_POSITION_H
