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

#if ! defined( EV_PLUGIN_MASK_TARGET_H )
#define EV_PLUGIN_MASK_TARGET_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class MASK_TARGET : public BASE
{
    public:
        void local();
        void operator=(CONTAINER&);                 // get mask_target from container
        void operator=(MASK_TARGET&);               // get mask_target from another mask_target
        
        int get_layer(int *value);
        int set_layer(int value);
};
#endif // EV_PLUGIN_MASK_TARGET_H
