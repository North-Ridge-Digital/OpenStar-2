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

#if ! defined( EV_PLUGIN_CLIPPER_H )
#define EV_PLUGIN_CLIPPER_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;
class VIZ_POSITION;
class ROTATION;


// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------
class CLIPPER : public BASE
{
public:
    void local();
    void operator=(CLIPPER&);               // get clipper from another clipper

    void operator=(int);                        // get the light by number

    int get_active(int *value);
    int set_active(int value);

    int get_show(bool *value);
    int set_show(bool value);
    int get_reverse(bool *value);
    int set_reverse(bool value);
    int get_container(CONTAINER&);
    int set_container(CONTAINER&);
    int get_track_container_active(bool *value);
    int set_track_container_active(bool value);

    int get_position(VIZ_POSITION &pos);
    int set_position(VIZ_POSITION &pos);

    int get_rotation(ROTATION &rot);
    int set_rotation(ROTATION &rot);
};

#endif // EV_PLUGIN_CLIPPER_H
