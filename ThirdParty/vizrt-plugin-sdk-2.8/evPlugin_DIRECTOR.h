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

#if ! defined( EV_PLUGIN_DIRECTOR_H )
#define EV_PLUGIN_DIRECTOR_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class DIRECTOR : public BASE
{
public:

    void operator=(CONTAINER&);                 // get director from container
    void operator=(char*);                      // get director by name
    void operator=(DIRECTOR&);                  // get director from another director

    int get_name(const char **name);
    int set_name(const char *name);

    int start_animation();
    int start_animation_rev();
    int stop_animation();
    int continue_animation();
    int continue_animation_rev();

    // The names below are wrong - should be set_frame() and get_frame
    //  as the parameter is time in seconds!
    int get_animation_frame(double *time);
    int set_animation_frame(double time);

    int get_timeline(double* time);
    int set_timeline(double time);

    // The offset values of the animation of a container
    int get_offset(double* time);
    int set_offset(double time);
};

#endif // EV_PLUGIN_DIRECTOR_H
