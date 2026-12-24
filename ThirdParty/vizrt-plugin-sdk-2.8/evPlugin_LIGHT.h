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

#if ! defined( EV_PLUGIN_LIGHT_H )
#define EV_PLUGIN_LIGHT_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class VIZ_POSITION;
class ROTATION;
class MATERIAL;
class CONTAINER;
class ANIMATION;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
//=========================================================================
// LIGHT OBJECT
//=========================================================================
class LIGHT : public BASE
{
public:
    void local();                               // not in use yet!! -> for light plugins
    void operator=(int);                        // get the light by number
    void operator=(LIGHT&);                     // copy ligth from another light

    int get_edited(bool *value);

    int get_active(int *value);
    int set_active(int value);

    enum type { LOCALLIGHT=1, SPOTLIGHT=2, INFINITELIGHT=3 };
    int get_type(int *value);                   // get the type -> enum type
    int set_type(int value);                    // set the type with type enum
    
    int get_position(VIZ_POSITION&);            // get the position of the light
    int set_position(VIZ_POSITION&);            // set the position of the light
    
    int get_direction(ROTATION&);               // get the direction of the light
    int set_direction(ROTATION&);               // set the direction of the light
    
    int get_attenuation(float *value);          // get attenuation of spotlight
    int set_attenuation(float value);           // set attenuation of spotlight

    int get_cutoff(float *value);               // get cutoff of spotlight
    int set_cutoff(float value);                // set cutoff of spotlight

    int get_color(MATERIAL&);                   // get the light color
    int set_color(MATERIAL&);                   // set the light color

    int get_pos_tracking(CONTAINER&);           // get the position tracking of the light
    int set_pos_tracking(CONTAINER&);           // set the position tracking of the light

    int get_rot_tracking(CONTAINER&);           // get the rotation tracking of the light
    int set_rot_tracking(CONTAINER&);           // set the rotation tracking of the light

    int get_pos_tracking_active(int *value);    // is the position tracking active or inactive
    int set_pos_tracking_active(int value);     // set the position tracking active or inactive

    int set_pos_tracking_reset();               // reset the position tracking

    int get_rot_tracking_active(int *value);    // is the rotation tracking active or inactive
    int set_rot_tracking_active(int value);     // set the rotation tracking active or inactive

    int set_rot_tracking_reset();               // reset the rotation tracking

    int get_animation(ANIMATION& animation);
    int create_animation();
    int delete_animation();
};


#endif // EV_PLUGIN_LIGHT_H
