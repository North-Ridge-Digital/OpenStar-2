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

#if ! defined( EV_PLUGIN_SHADER_H )
#define EV_PLUGIN_SHADER_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class PLUGIN_PARAMETER;

// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------


class SHADER : public BASE
{ 
public:

    void operator=(SHADER&);                    // shader plugin
    
    int set(PLUGIN_PARAMETER&);                 // with class PLUGIN_PARAMETER you can manipulate all values of shader plugin
    int get(PLUGIN_PARAMETER&);                 // with class PLUGIN_PARAMETER get all values of shader plugin
    
    int dispatcher(unsigned long msg, unsigned long param, unsigned long& ret);
    int active(int); 
};


#endif // EV_PLUGIN_SHADER_H
