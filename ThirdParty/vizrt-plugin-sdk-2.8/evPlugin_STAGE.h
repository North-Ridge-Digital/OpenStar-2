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

#if ! defined( EV_PLUGIN_STAGE_H )
#define EV_PLUGIN_STAGE_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class DIRECTOR;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class STAGE : public BASE
{
public:

    int start_animation();
    int start_animation_rev();
    int stop_animation();
    int continue_animation();
    int continue_animation_rev();

    int get_timeline(double* time);
    int set_timeline(double time);

    // The names below are wrong - should be set_frame() and get_frame
    //  as the parameter is time in seconds!
    int get_animation_frame(double *timeInSeconds);
    int set_animation_frame(double timeInSeconds);

    // this will return the time which was used in the last SHOW or SHOW_POST
    // command for the stage
    int get_time_set_by_show_command(double *timeInSeconds);

    int get_director(const char *name, DIRECTOR& dir);

    int add_director(const char* name, DIRECTOR& dir);
int get_director_list(DIRECTOR  director_array[], int size_array);
};
#endif // EV_PLUGIN_STAGE_H
