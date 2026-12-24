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

#if ! defined( EV_PLUGIN_CENTER_H )
#define EV_PLUGIN_CENTER_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;


// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------
//=========================================================================
// CENTER OBJECT
//=========================================================================
class CENTER : public BASE
{ 
public:

    void local();                               // get center of container, on which plugin is dragged on
    void operator=(char*);                      // center of container with containername
    void operator=(CONTAINER&);                 // center of CONTAINER
    void operator=(CENTER&);                    // copy center from another center
            
    int set(float x, float y, float z);         // set center values
    int get(float *x, float *y, float *z);      // get center values
};

#endif // EV_PLUGIN_CENTER_H
