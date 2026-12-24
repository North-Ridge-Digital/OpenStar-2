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

#if ! defined( EV_PLUGIN_SCALING_H )
#define EV_PLUGIN_SCALING_H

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
// SCALING OBJECT
//=========================================================================
class SCALING : public BASE
{ 
public:

    void local();                               // get scaling of container, on which plugin is dragged on
    void operator=(char*);                      // scaling of container with containername
    void operator=(CONTAINER&);                 // scaling of CONTAINER
    void operator=(SCALING&);                   // copy scaling from another scaling

    int set(float x, float y, float z);         // set scaling values
    int get(float *x, float *y, float *z);      // get scaling values

    int get_animation(ANIMATION& animation);
    int create_animation();
    int delete_animation();
};


#endif // EV_PLUGIN_SCALING_H
