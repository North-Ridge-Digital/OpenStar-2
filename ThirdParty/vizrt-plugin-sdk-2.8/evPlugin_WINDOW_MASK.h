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

#if ! defined( EV_PLUGIN_WINDOW_MASK_H )
#define EV_PLUGIN_WINDOW_MASK_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class WINDOW_MASK : public BASE
{
public:
    void local();
    void operator=(CONTAINER&);
    void operator=(WINDOW_MASK&);

    int get_position(float *xpos, float *ypos);
    int set_position(float xpos, float ypos);

    int get_size(float *width, float *height);
    int set_size(float width, float height);

    int get_inherit(bool *value);
    int set_inherit(bool value);

    int get_container(CONTAINER&);
    int set_container(CONTAINER&);
    int get_track_container_active(bool *value);
    int set_track_container_active(bool value);
};
#endif // EV_PLUGIN_WINDOW_MASK_H
