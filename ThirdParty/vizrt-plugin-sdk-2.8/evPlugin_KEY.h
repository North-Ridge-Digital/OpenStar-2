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

#if ! defined( EV_PLUGIN_KEY_H )
#define EV_PLUGIN_KEY_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
//=========================================================================
// KEY OBJECT
//=========================================================================
class KEY : public BASE
{ 
public:

    void local();                               // get key of container, on which plugin is dragged on
    void operator=(char*);                      // key of container with containername
    void operator=(CONTAINER&);                 // key of CONTAINER
    void operator=(KEY&);                       // copy key from another key
             
    int set_draw_rgb(int value);                // draw rgb 1 don't 0
    int get_draw_rgb(int *value);               // get draw rgb flag

    int set_draw_key(int value);                // draw key 1 don't 0
    int get_draw_key(int *value);               // get draw key flag

    int set_automatic_alpha(int value);         // automatic alpha on 1 off 0
    int get_automatic_alpha(int *value);        // get automatic alpha flag

    int set_alpha(float value);                 // set alpha value -> only if automatic alpha is off
    int get_alpha(float *value);                // get alpha value
};

#endif // EV_PLUGIN_KEY_H
