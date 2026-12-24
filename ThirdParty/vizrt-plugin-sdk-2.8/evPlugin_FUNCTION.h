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

#if ! defined( EV_PLUGIN_FUNCTION_H )
#define EV_PLUGIN_FUNCTION_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class PLUGIN_PARAMETER;
class ANIMATION;


// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------
//=========================================================================
// FUNCTION OBJECT
//=========================================================================
class FUNCTION : public BASE
{ 
public:

    void operator=(FUNCTION&);                  // function plugin
    
    int set(PLUGIN_PARAMETER&);                 // with class PLUGIN_PARAMETER you can manipulate all values of functionplugin
    int get(PLUGIN_PARAMETER&);                 // with class PLUGIN_PARAMETER get all values of functionplugin
    
    // returns a pointer to the name string in Viz. Do NOT modify!!!
    int get_type(char** value);
    
    // if you are not really really sure about what you are doing with this, don't use this !
    int get_dataptr(void** ptr);                // get the pointer to the data in the functionplugin

    int dispatcher(unsigned long msg, unsigned long param, unsigned long& ret);

    int get_animation(ANIMATION& animation);
    int create_animation();
    int delete_animation();
};

#endif // EV_PLUGIN_FUNCTION_H
