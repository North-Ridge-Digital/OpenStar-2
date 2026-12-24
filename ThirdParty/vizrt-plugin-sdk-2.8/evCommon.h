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

#ifndef __EV_COMMON_H__
#define __EV_COMMON_H__



#define EV_MOUSE_BUTPRESS 1
#define EV_MOUSE_ENTER    2


#ifndef DECLARE_VIZHANDLE
    #define DECLARE_VIZHANDLE(_type_)   typedef unsigned short _type_;
#endif

// plugin-instance handle; currently not used, supplied for the future ;-)

#ifndef HPLUGININSTANCE_DEFINED
DECLARE_VIZHANDLE (HPLUGININSTANCE);    // plugin-instance handle
#define HPLUGININSTANCE_DEFINED
#endif

#ifndef HEDITOR_DEFINED
DECLARE_VIZHANDLE (HEDITOR);    // viz-editor handle
#define HEDITOR_DEFINED
#endif

//#ifndef _MSC_VER
//#ifndef _BOOL
///* bool not predefined */ 
//#define bool unsigned char 
//#define false  0 
//#define true   1 
//#endif /* _BOOL */
//#endif /* Microsoft Visual C has bool define */



//
#define evPLUGIN_POLLUTE
//
#include "evPlugin_PLUGINFUNC.h"
#include "evPlugin_PLUGINEXTERN.h"
#include "evPlugin_MATH.h"
//
#undef evPLUGIN_POLLUTE
//




#ifdef __cplusplus
extern "C" {
#endif



#ifdef __cplusplus
}
#endif

#endif // __EV_COMMON_H__
