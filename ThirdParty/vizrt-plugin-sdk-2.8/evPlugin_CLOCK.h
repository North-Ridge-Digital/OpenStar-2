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

#if ! defined( EV_PLUGIN_CLOCK_H )
#define EV_PLUGIN_CLOCK_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------

// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------
class CLOCK : public BASE
{
    public:
        enum clock_direction    { UP, DOWN };
        
        // constructor/destructor
        CLOCK()                 { object_id = -1; }
        CLOCK(const int which)  { get_clock(which); }
        ~CLOCK()                { /* do nothing */ }
        
        int get_clock(const int which);
        
        int set_time(const double time);
        int set_time(const double hr, const double min, const double sec, const double sec100);
        
        int get_time(double *time);
        int get_time(double *hr, double *min, double *sec, double *sec100);
        
        int start();
        int stop();
        int cont();
        int get_is_running(bool *flag);
        
        int get_limit(double *value);
        int set_limit(const double value);        
        int add_time_diff(const double value);
        int get_direction(clock_direction *dir);
        int set_direction(const clock_direction dir);
};

#endif // EV_PLUGIN_CLOCK_H
